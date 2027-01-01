/*
 * lxa - text.datatype: what all text objects have in common.
 *
 * Part of lxa. Licensed under the MIT License.
 *
 * The object holds the text (TDTA_Buffer) and a list of lines
 * (TDTA_LineList) that a subclass such as ascii.datatype makes of it.  This
 * class loads the text, draws the lines, scrolls, lets the user mark text
 * with the mouse and copies or saves it.  A program that wants marking sets
 * DTSIF_DRAGSELECT in the object's DTSpecialInfo before the button goes
 * down; without it a double click reports the word under the pointer.
 * Behaviour: probes datatypes/text, textwin and textmouse.  Deliberately
 * different: 3.1's DTM_CLEARSELECTED inverts the text it shows, lxa's
 * removes the marking.
 */
#include <datatypes/textclass.h>
#include <devices/inputevent.h>
#include <graphics/gfxbase.h>
#include <graphics/gfxmacros.h>
#include <libraries/iffparse.h>
#include <clib/iffparse_protos.h>
#include <clib/dos_protos.h>
#include <clib/datatypes_protos.h>
#include <clib/diskfont_protos.h>
#include <inline/iffparse.h>
#include <inline/dos.h>
#include <inline/datatypes.h>
#include <inline/diskfont.h>

#include "../gadgets/classlib.h"
#include "dtpriv.h"

/* a place in the text */
struct Place
{
    LONG   row, x;              /* line and pixel, as in DTA_SelectDomain */
    STRPTR ptr;
};

struct Txt
{
    struct List      lines;
    STRPTR           buf;
    ULONG            buflen;
    struct TextAttr  attr;
    struct TextAttr *attrp;
    struct TextFont *font;
    STRPTR           delim;
    BOOL             wrap;

    /* found while drawing, valid until the lines change */
    struct Line     *cnode;     /* first segment of line crow */
    LONG             crow;
    UBYTE            mask;      /* bit planes the pens need; 0: not known */

    BOOL             marked;    /* there is a selection */
    BOOL             drawn;     /* once at least */
    BOOL             marking;   /* the button is down and DTSIF_DRAGSELECT set */
    BOOL             scrolled;
    struct Place     from, to;
    struct Rectangle domain;    /* DTA_SelectDomain */
    ULONG            secs, micros;
    STRPTR           word;      /* of the last double click */
    BOOL             tellword;
};

const char  classlib_LibName[]    = TEXTDTCLASS;
const char  classlib_LibID[]      = "text 40.1 (31.12.2026)\r\n";
const UWORD classlib_Version      = 40;
const UWORD classlib_Revision     = 1;
const char  classlib_SuperClass[] = DATATYPESCLASS;
const UWORD classlib_InstSize     = sizeof(struct Txt);

struct DosLibrary *DOSBase = NULL;
struct Library    *IFFParseBase = NULL;
struct Library    *DataTypesBase = NULL;
struct Library    *DiskfontBase = NULL;

static Class *text_engine(register struct ClassLibBase *base __asm("a6"))
{
    return base->cb_Class;
}

APTR classlib_FuncTab[] =
{
    (APTR)classlib_Open,
    (APTR)classlib_Close,
    (APTR)classlib_Expunge,
    (APTR)classlib_ExtFunc,
    (APTR)text_engine,
    (APTR)-1
};

BOOL classlib_Setup(void)
{
    DOSBase       = (struct DosLibrary *)OpenLibrary((STRPTR)"dos.library", 39);
    IFFParseBase  = OpenLibrary((STRPTR)"iffparse.library", 39);
    DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);
    return DOSBase && IFFParseBase && DataTypesBase;
}

void classlib_Cleanup(void)
{
    if (DiskfontBase)  CloseLibrary(DiskfontBase);
    if (DataTypesBase) CloseLibrary(DataTypesBase);
    if (IFFParseBase)  CloseLibrary(IFFParseBase);
    if (DOSBase)       CloseLibrary((struct Library *)DOSBase);
    DiskfontBase = DataTypesBase = IFFParseBase = NULL;
    DOSBase = NULL;
}

static ULONG text_methods[] =
{
    OM_NEW, OM_GET, OM_SET, OM_UPDATE, OM_DISPOSE, GM_LAYOUT, GM_HITTEST, GM_GOACTIVE, GM_HANDLEINPUT, GM_RENDER,
    DTM_CLEARSELECTED, DTM_PRINT, DTM_COPY, DTM_WRITE, ~0UL
};

static struct DTSpecialInfo *special(Object *o)
{
    return (struct DTSpecialInfo *)((struct Gadget *)o)->SpecialInfo;
}

/* ---- loading ------------------------------------------------------------- */

static BOOL load(struct Txt *t, Object *o)
{
    struct DataType *dt = (struct DataType *)get1(o, DTA_DataType);
    ULONG source = get1(o, DTA_SourceType);
    APTR handle = (APTR)get1(o, DTA_Handle);
    LONG size;

    if ((source != DTST_FILE && source != DTST_CLIPBOARD) || !handle || t->buf)
        return TRUE;

    if (source == DTST_CLIPBOARD || (dt && (dt->dtn_Header->dth_Flags & DTF_TYPE_MASK) == DTF_IFF))
    {
        struct IFFHandle *iff = handle;
        struct ContextNode *cn;
        if (!StopChunk(iff, ID_FTXT, ID_CHRS) && !ParseIFF(iff, IFFPARSE_SCAN) && (cn = CurrentChunk(iff)))
        {
            if (!(t->buf = AllocVec(cn->cn_Size + 1, MEMF_PUBLIC | MEMF_CLEAR)))
                return FALSE;
            size = ReadChunkBytes(iff, t->buf, cn->cn_Size);
            t->buflen = size > 0 ? size : 0;
        }
        return TRUE;
    }

    Seek((BPTR)handle, 0, OFFSET_END);
    size = Seek((BPTR)handle, 0, OFFSET_BEGINNING);
    if (size < 0)
        return FALSE;
    if (!(t->buf = AllocVec(size + 1, MEMF_PUBLIC)))
        return FALSE;
    size = Read((BPTR)handle, t->buf, size);
    Seek((BPTR)handle, 0, OFFSET_BEGINNING);        /* a subclass may want to read it itself */
    if (size < 0)
        return FALSE;
    t->buf[size] = 0;
    t->buflen = size;
    return TRUE;
}

static void set_font(struct Txt *t, struct TextAttr *ta)
{
    static struct TextAttr topaz8 = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct TextFont *f = NULL;

    if (ta && ta->ta_Name)
    {
        f = OpenFont(ta);
        if (!f || f->tf_YSize != ta->ta_YSize)
        {
            struct Process *me = (struct Process *)FindTask(NULL);
            if (!DiskfontBase && me->pr_Task.tc_Node.ln_Type == NT_PROCESS)
                DiskfontBase = OpenLibrary((STRPTR)"diskfont.library", 36);
            if (DiskfontBase && me->pr_Task.tc_Node.ln_Type == NT_PROCESS)
            {
                struct TextFont *d = OpenDiskFont(ta);
                if (d)
                {
                    if (f)
                        CloseFont(f);
                    f = d;
                }
            }
        }
    }
    if (!f && !(f = OpenFont(&topaz8)))
        return;
    if (t->font)
        CloseFont(t->font);
    t->font = f;
    t->attr.ta_Name  = (STRPTR)f->tf_Message.mn_Node.ln_Name;
    t->attr.ta_YSize = f->tf_YSize;
    t->attr.ta_Style = f->tf_Style;
    t->attr.ta_Flags = f->tf_Flags;
}

/* ---- lines --------------------------------------------------------------- */

static struct Line *first_line(struct Txt *t)
{
    struct Line *n = (struct Line *)t->lines.lh_Head;
    return n && n->ln_Link.mln_Succ ? n : NULL;
}

static struct Line *next_line(struct Line *n)
{
    n = (struct Line *)n->ln_Link.mln_Succ;
    return n->ln_Link.mln_Succ ? n : NULL;
}

static void lines_changed(struct Txt *t)
{
    t->cnode = NULL;
    t->mask = 0;
}

/* the first segment of a line; NULL behind the last */
static struct Line *find_row(struct Txt *t, LONG row)
{
    struct Line *n = first_line(t);
    LONG r = 0;

    if (t->cnode && t->crow <= row)
    {
        n = t->cnode;
        r = t->crow;
    }
    while (n && r < row)
    {
        if (n->ln_Flags & LNF_LF)
            r++;
        n = next_line(n);
    }
    if (n)
    {
        t->cnode = n;
        t->crow = row;
    }
    return n;
}

static LONG char_width(struct Txt *t, UBYTE c)
{
    struct TextFont *f = t->font;
    LONG i, w = f->tf_XSize;

    if (!f->tf_CharSpace && !f->tf_CharKern)
        return w;
    i = c < f->tf_LoChar || c > f->tf_HiChar ? f->tf_HiChar - f->tf_LoChar + 1 : c - f->tf_LoChar;
    if (f->tf_CharSpace)
        w = ((WORD *)f->tf_CharSpace)[i];
    if (f->tf_CharKern)
        w += ((WORD *)f->tf_CharKern)[i];
    return w;
}

/* ---- marking ------------------------------------------------------------- */

/* the character at a pixel of the text: its line, left edge and address;
 * in front of a segment (a tab) the segment's first character, behind the
 * line its end.  Returns the character's width, 0 at the end of a line. */
static LONG locate(struct Txt *t, LONG x, LONG row, struct Place *p, struct Line **seg)
{
    struct Line *n = find_row(t, row), *last = NULL;
    LONG cx, w;
    ULONG i;

    p->row = row;
    p->x = 0;
    p->ptr = t->buf + t->buflen;
    if (seg)
        *seg = NULL;
    for (; n; n = next_line(n))
    {
        if (n->ln_TextLen && x < n->ln_XOffset + n->ln_Width)
        {
            cx = n->ln_XOffset;
            for (i = 0; i < n->ln_TextLen; i++, cx += w)
            {
                w = char_width(t, n->ln_Text[i]);
                if (x < cx + w || i + 1 == n->ln_TextLen)
                {
                    p->x = cx;
                    p->ptr = n->ln_Text + i;
                    if (seg)
                        *seg = n;
                    return w;
                }
            }
        }
        last = n;
        if (n->ln_Flags & LNF_LF)
            break;
    }
    if (last)
    {
        p->x = last->ln_XOffset + last->ln_Width;
        p->ptr = last->ln_Text + last->ln_TextLen;
    }
    return 0;
}

/* what of a line is shown inverted; the character under the pointer
 * belongs to it although it is not copied, as on 3.1 */
static BOOL marked_part(struct Txt *t, LONG row, LONG unit, LONG *x0, LONG *x1)
{
    struct Place *a = &t->from, *b = &t->to;
    LONG ax = a->x, bx = b->x + unit;

    if (!t->marked && !t->marking)
        return FALSE;
    if (b->row < a->row || (b->row == a->row && b->x < a->x))
    {
        ax = b->x + unit;
        bx = a->x + unit;
        a = &t->to;
        b = &t->from;
    }
    if (row < a->row || row > b->row)
        return FALSE;
    *x0 = row == a->row ? ax : 0;
    *x1 = row == b->row ? bx : 0x7fff;
    return *x1 > *x0;
}

static BOOL marked_text(struct Txt *t, STRPTR *s, LONG *n)
{
    STRPTR a = t->from.ptr, b = t->to.ptr;

    if (!t->marked)
        return FALSE;
    *s = a < b ? a : b;
    *n = a < b ? b - a : a - b;
    return TRUE;
}

/* ---- drawing ------------------------------------------------------------- */

/* a character that is only partly in the box: x < 0 or x + cw > width */
static void cut_char(struct Txt *t, struct RastPort *rp, struct IBox *b, LONG x, LONG y, LONG cw, struct Line *n, UBYTE c)
{
    struct RastPort tmp;
    LONG vu = t->font->tf_YSize, x0 = x < 0 ? -x : 0, x1 = x + cw > b->Width ? b->Width - x : cw;

    if (x1 <= x0)
        return;
    InitRastPort(&tmp);
    if (!(tmp.BitMap = AllocBitMap(cw + 16, vu, GetBitMapAttr(rp->BitMap, BMA_DEPTH), BMF_CLEAR, rp->BitMap)))
        return;
    SetFont(&tmp, t->font);
    SetABPenDrMd(&tmp, (UBYTE)n->ln_FgPen, (UBYTE)n->ln_BgPen, JAM2);
    SetSoftStyle(&tmp, n->ln_Style, 0xff);
    Move(&tmp, 0, t->font->tf_Baseline);
    Text(&tmp, &c, 1);
    WaitBlit();
    BltBitMapRastPort(tmp.BitMap, x0, 0, rp, b->Left + x + x0, y, x1 - x0, vu, 0xc0);
    WaitBlit();
    FreeBitMap(tmp.BitMap);
}

static void draw(struct Txt *t, Object *o, struct RastPort *rp, LONG row0, LONG row1)
{
    struct DTSpecialInfo *si = special(o);
    struct IBox *b = (struct IBox *)get1(o, DTA_Domain);
    LONG vu = si->si_VertUnit, hu = si->si_HorizUnit, top = si->si_TopVert, left = si->si_TopHoriz * hu;
    LONG vis = si->si_VisVert, row, x0, x1;
    struct Line *n;
    UBYTE oldmask;

    if (!b || !rp || !t->font || b->Width <= 0 || b->Height <= 0)
        return;
    if (!t->mask)
    {
        UBYTE pens = 0;
        for (n = first_line(t); n; n = next_line(n))
            pens |= (UBYTE)n->ln_FgPen | (UBYTE)n->ln_BgPen;
        for (t->mask = 1; t->mask < pens; t->mask = t->mask << 1 | 1) ;
    }
    t->drawn = TRUE;
    /* only the planes the pens need, as on 3.1 */
    oldmask = rp->Mask;
    rp->Mask = oldmask & t->mask;
    SetFont(rp, t->font);
    SetDrMd(rp, JAM2);

    for (row = row0 > top ? row0 : top; row <= row1 && row < top + vis; row++)
    {
        LONG y = b->Top + (row - top) * vu, done = 0;

        for (n = find_row(t, row); n; n = next_line(n))
        {
            STRPTR s = n->ln_Text;
            LONG len = n->ln_TextLen, x = n->ln_XOffset - left, w = 0, k;

            while (len > 0 && x < 0)
            {
                LONG cw = char_width(t, *s);
                if (x + cw > 0)
                {
                    cut_char(t, rp, b, x, y, cw, n, *s);
                    done = x + cw;
                }
                x += cw;
                s++;
                len--;
            }
            for (k = 0; k < len; k++)
            {
                LONG cw = char_width(t, s[k]);
                if (x + w + cw > b->Width)
                    break;
                w += cw;
            }
            if (x > done && x < b->Width)
            {
                SetAPen(rp, 0);
                RectFill(rp, b->Left + done, y, b->Left + x - 1, y + vu - 1);
                done = x;
            }
            if (k > 0)
            {
                SetAPen(rp, (UBYTE)n->ln_FgPen);
                SetBPen(rp, (UBYTE)n->ln_BgPen);
                SetSoftStyle(rp, n->ln_Style, 0xff);
                Move(rp, b->Left + x, y + t->font->tf_Baseline);
                Text(rp, s, k);
                done = x + w;
            }
            if (k < len && x + w < b->Width)
            {
                cut_char(t, rp, b, x + w, y, char_width(t, s[k]), n, s[k]);
                done = b->Width;
            }
            if (n->ln_Flags & LNF_LF)
                break;
        }
        if (done < b->Width)
        {
            SetAPen(rp, 0);
            RectFill(rp, b->Left + done, y, b->Left + b->Width - 1, y + vu - 1);
        }
        if (marked_part(t, row, hu, &x0, &x1))
        {
            x0 -= left;
            x1 -= left;
            if (x0 < 0)        x0 = 0;
            if (x1 > b->Width) x1 = b->Width;
            if (x1 > x0)
            {
                SetDrMd(rp, COMPLEMENT);
                RectFill(rp, b->Left + x0, y, b->Left + x1 - 1, y + vu - 1);
                SetDrMd(rp, JAM2);
            }
        }
    }
    if (row1 >= top + vis && vis * vu < b->Height)
    {
        SetAPen(rp, 0);
        RectFill(rp, b->Left, b->Top + vis * vu, b->Left + b->Width - 1, b->Top + b->Height - 1);
    }
    SetSoftStyle(rp, FS_NORMAL, 0xff);
    rp->Mask = oldmask;
}

static void render(struct Txt *t, Object *o, struct RastPort *rp, LONG row0, LONG row1)
{
    ObtainSemaphore(&special(o)->si_Lock);
    draw(t, o, rp, row0, row1);
    ReleaseSemaphore(&special(o)->si_Lock);
}

#define ALL_ROWS 0, 0x7fffffff

static void redraw(struct Txt *t, Object *o, struct GadgetInfo *gi, LONG row0, LONG row1)
{
    struct RastPort *rp;

    if (gi && gi->gi_Window && (rp = ObtainGIRPort(gi)))
    {
        render(t, o, rp, row0, row1);
        ReleaseGIRPort(rp);
    }
}

static void unmark(struct Txt *t, Object *o, struct GadgetInfo *gi)
{
    BOOL was = t->marked || t->marking;

    t->marked = t->marking = FALSE;
    special(o)->si_Flags &= ~(DTSIF_HIGHLIGHT | DTSIF_DRAGGING | DTSIF_DRAGSELECT);
    if (was)
        redraw(t, o, gi, ALL_ROWS);
}

/* ---- the mouse ----------------------------------------------------------- */

static BOOL is_delim(struct Txt *t, UBYTE c)
{
    const UBYTE *d = t->delim ? t->delim : (const UBYTE *)" \"()*,-;<>[]";

    if (c < 32)
        return TRUE;
    while (*d)
        if (*d++ == c)
            return TRUE;
    return FALSE;
}

/* the word at a place, within its segment; NULL if there is none */
static STRPTR word_at(struct Txt *t, LONG x, LONG row, LONG *len)
{
    struct Line *n;
    struct Place p;
    STRPTR s, e;

    if (!locate(t, x, row, &p, &n) || !n || x < n->ln_XOffset || is_delim(t, *p.ptr))
        return NULL;
    for (s = p.ptr; s > n->ln_Text && !is_delim(t, s[-1]); s--) ;
    for (e = p.ptr + 1; e < n->ln_Text + n->ln_TextLen && !is_delim(t, *e); e++) ;
    *len = e - s;
    return s;
}

static ULONG go_active(struct Txt *t, Object *o, struct gpInput *m)
{
    struct DTSpecialInfo *si = special(o);
    LONG x = m->gpi_Mouse.X + si->si_TopHoriz * si->si_HorizUnit, row = si->si_TopVert + m->gpi_Mouse.Y / si->si_VertUnit;
    ULONG r = GMR_NOREUSE;
    BOOL select = (si->si_Flags & DTSIF_DRAGSELECT) != 0;
    STRPTR w;
    LONG len;

    if (!m->gpi_IEvent || !t->font)
        return GMR_NOREUSE;
    unmark(t, o, m->gpi_GInfo);
    t->scrolled = t->tellword = FALSE;

    ObtainSemaphore(&si->si_Lock);
    if (select)
    {
        locate(t, x, row, &t->from, NULL);
        t->to = t->from;
        t->marking = TRUE;
        si->si_Flags |= DTSIF_DRAGSELECT | DTSIF_DRAGGING;
        r = GMR_MEACTIVE;
    }
    else if ((w = word_at(t, x, row, &len)))
    {
        ULONG s = m->gpi_IEvent->ie_TimeStamp.tv_secs, u = m->gpi_IEvent->ie_TimeStamp.tv_micro;
        r = GMR_MEACTIVE;
        if (DoubleClick(t->secs, t->micros, s, u))
        {
            if (t->word)
                FreeVec(t->word);
            if ((t->word = AllocVec(len + 1, MEMF_PUBLIC)))
            {
                CopyMem(w, t->word, len);
                t->word[len] = 0;
                t->tellword = TRUE;
            }
            s = u = 0;
            r = GMR_NOREUSE | GMR_VERIFY;
        }
        t->secs = s;
        t->micros = u;
    }
    ReleaseSemaphore(&si->si_Lock);
    if (t->marking)
        redraw(t, o, m->gpi_GInfo, t->from.row, t->from.row);
    if (r == GMR_MEACTIVE)
        ((struct Gadget *)o)->Flags |= GFLG_SELECTED;
    return r;
}

static ULONG handle_input(Class *cl, struct Txt *t, Object *o, struct gpInput *m)
{
    struct DTSpecialInfo *si = special(o);
    struct InputEvent *ie = m->gpi_IEvent;
    struct IBox *b = (struct IBox *)get1(o, DTA_Domain);
    LONG x = m->gpi_Mouse.X, y = m->gpi_Mouse.Y, dx = 0, dy = 0, top = si->si_TopVert, left = si->si_TopHoriz, old, row;

    if (ie && ie->ie_Class == IECLASS_RAWMOUSE && ie->ie_Code == IECODE_RBUTTON)
        return GMR_REUSE;

    if (!(ie && ie->ie_Class == IECLASS_RAWMOUSE && ie->ie_Code == (IECODE_LBUTTON | IECODE_UP_PREFIX)) && b)
    {
        /* outside the box: scroll by one with every event */
        if (y < 0)               dy = -1;
        else if (y >= b->Height) dy = 1;
        if (x < 0)               dx = -1;
        else if (x >= b->Width)  dx = 1;
        if (dx || dy)
        {
            struct TagItem s[3];
            struct opSet set;
            tag(&s[0], DTA_TopVert, top + dy);
            tag(&s[1], DTA_TopHoriz, left + dx);
            tag(&s[2], TAG_DONE, 0);
            set.MethodID = OM_SET;
            set.ops_AttrList = s;
            set.ops_GInfo = NULL;
            CL_DoSuperMethodA(cl, o, (Msg)&set);
        }
    }
    if (b)
    {
        if (y < 0)                                y = 0;
        if (y >= b->Height)                       y = b->Height - 1;
        if (x < 0)                                x = 0;
        if (x >= b->Width)                        x = b->Width - 1;
    }
    old = t->to.row;
    if (t->marking)
    {
        row = si->si_TopVert + y / si->si_VertUnit;
        if (row >= si->si_TotVert)
            row = si->si_TotVert - 1;
        if (row < 0)
            row = 0;
        ObtainSemaphore(&si->si_Lock);
        locate(t, x + si->si_TopHoriz * si->si_HorizUnit, row, &t->to, NULL);
        ReleaseSemaphore(&si->si_Lock);
    }
    if (top != si->si_TopVert || left != si->si_TopHoriz)
    {
        t->scrolled = TRUE;
        redraw(t, o, m->gpi_GInfo, ALL_ROWS);
    }
    else if (t->marking)
        redraw(t, o, m->gpi_GInfo, old < t->to.row ? old : t->to.row, old > t->to.row ? old : t->to.row);

    if (ie && ie->ie_Class == IECLASS_RAWMOUSE && ie->ie_Code == (IECODE_LBUTTON | IECODE_UP_PREFIX))
    {
        *m->gpi_Termination = 0;
        return GMR_NOREUSE | GMR_VERIFY;
    }
    return GMR_MEACTIVE;
}

/* the program hears about it after the gadget's own message */
static void go_inactive(struct Txt *t, Object *o, struct GadgetInfo *gi)
{
    struct DTSpecialInfo *si = special(o);
    struct TagItem s[6];
    LONG i = 0;

    ((struct Gadget *)o)->Flags &= ~GFLG_SELECTED;
    if (t->marking)
    {
        t->marking = FALSE;
        t->marked = TRUE;
        t->domain.MinX = t->from.x;
        t->domain.MinY = t->from.row < t->to.row ? t->from.row : t->to.row;
        t->domain.MaxX = t->to.x + si->si_HorizUnit;
        t->domain.MaxY = t->from.row < t->to.row ? t->to.row : t->from.row;
        si->si_Flags = (si->si_Flags & ~(DTSIF_DRAGGING | DTSIF_DRAGSELECT)) | DTSIF_HIGHLIGHT;
    }
    else if (!t->tellword && !t->scrolled)
        return;
    tag(&s[i++], GA_ID, ((struct Gadget *)o)->GadgetID);
    if (t->tellword)
        tag(&s[i++], TDTA_WordSelect, (ULONG)t->word);
    tag(&s[i++], DTA_TopVert, si->si_TopVert);
    tag(&s[i++], DTA_TopHoriz, si->si_TopHoriz);
    tag(&s[i++], DTA_Busy, FALSE);
    tag(&s[i], TAG_DONE, 0);
    t->tellword = t->scrolled = FALSE;
    notify(o, gi, s);
}

/* ---- copying and saving -------------------------------------------------- */

static BOOL write_ftxt(struct IFFHandle *iff, STRPTR s, LONG n)
{
    return !PushChunk(iff, ID_FTXT, ID_FORM, IFFSIZE_UNKNOWN) && !PushChunk(iff, 0, ID_CHRS, n) &&
           WriteChunkBytes(iff, s, n) == n && !PopChunk(iff) && !PopChunk(iff);
}

static ULONG save(struct Txt *t, BPTR fh, ULONG mode)
{
    struct IFFHandle *iff;
    BOOL ok = FALSE;

    if (!fh)
        return TRUE;
    if (mode == DTWM_RAW)
        return Write(fh, t->buf, t->buflen) == (LONG)t->buflen;
    if (!(iff = AllocIFF()))
        return FALSE;
    iff->iff_Stream = (ULONG)fh;
    InitIFFasDOS(iff);
    if (!OpenIFF(iff, IFFF_WRITE))
    {
        ok = write_ftxt(iff, t->buf, t->buflen);
        CloseIFF(iff);
    }
    FreeIFF(iff);
    return ok;
}

/* the marked text, or all of it */
static ULONG copy(struct Txt *t)
{
    struct IFFHandle *iff;
    STRPTR s = t->buf;
    LONG n = t->buflen;
    BOOL ok = FALSE;

    marked_text(t, &s, &n);
    if (!s || !(iff = AllocIFF()))
        return FALSE;
    if ((iff->iff_Stream = (ULONG)OpenClipboard(0)))
    {
        InitIFFasClip(iff);
        if (!OpenIFF(iff, IFFF_WRITE))
        {
            ok = write_ftxt(iff, s, n);
            CloseIFF(iff);
        }
        CloseClipboard((struct ClipboardHandle *)iff->iff_Stream);
    }
    FreeIFF(iff);
    return ok;
}

/* ---- the class ----------------------------------------------------------- */

static void set_attrs(struct Txt *t, struct TagItem *tags, BOOL isnew)
{
    struct TagItem *i, *state = tags;

    while ((i = NextTagItem(&state)))
        switch (i->ti_Tag)
        {
            case TDTA_Buffer:       /* the object frees it */
                if (t->buf && t->buf != (STRPTR)i->ti_Data)
                    FreeVec(t->buf);
                t->buf = (STRPTR)i->ti_Data;
                t->marked = t->marking = FALSE;
                break;
            case TDTA_BufferLen: t->buflen = i->ti_Data; break;
            case TDTA_WordDelim: t->delim = (STRPTR)i->ti_Data; break;
            case TDTA_WordWrap:  t->wrap = i->ti_Data != 0; break;
            case DTA_TextAttr:   if (!isnew) set_font(t, (struct TextAttr *)i->ti_Data); break;
            case DTA_TotalVert:  lines_changed(t); break;
        }
}

static BOOL get_attr(struct Txt *t, ULONG id, ULONG *v)
{
    switch (id)
    {
        case DTA_Methods:      *v = (ULONG)text_methods; return TRUE;
        case DTA_TextAttr:     *v = (ULONG)&t->attr; return TRUE;
        case DTA_TextFont:     *v = (ULONG)t->font; return TRUE;
        case DTA_SelectDomain: *v = t->marked ? (ULONG)&t->domain : 0; return TRUE;
        case TDTA_Buffer:      *v = (ULONG)t->buf; return TRUE;
        case TDTA_BufferLen:   *v = t->buflen; return TRUE;
        case TDTA_LineList:    *v = (ULONG)&t->lines; return TRUE;
        case TDTA_WordWrap:    *v = t->wrap; return TRUE;
    }
    return FALSE;
}

ULONG classlib_Dispatcher(register Class *cl __asm("a0"), register Object *o __asm("a2"),
                          register Msg msg __asm("a1"))
{
    struct Txt *t;

    if (msg->MethodID == OM_NEW)
    {
        struct TagItem *tags = ((struct opSet *)msg)->ops_AttrList, u[3];
        struct opSet s;
        UBYTE *z;
        ULONG i;

        if (!(o = (Object *)CL_DoSuperMethodA(cl, o, msg)))
            return 0;
        t = INST_DATA(cl, o);
        for (z = (UBYTE *)t, i = 0; i < sizeof(*t); i++)
            z[i] = 0;
        t->lines.lh_Head = (struct Node *)&t->lines.lh_Tail;
        t->lines.lh_TailPred = (struct Node *)&t->lines.lh_Head;
        set_attrs(t, tags, TRUE);
        set_font(t, (struct TextAttr *)GetTagData(DTA_TextAttr, 0, tags));
        SetIoErr(0);
        if (!t->font || !load(t, o))
        {
            LONG err = IoErr();
            CL_CoerceMethodA(cl, o, (Msg)&(ULONG){ OM_DISPOSE });
            SetIoErr(err ? err : ERROR_NO_FREE_STORE);
            return 0;
        }
        tag(&u[0], DTA_VertUnit, t->font->tf_YSize);
        tag(&u[1], DTA_HorizUnit, t->font->tf_Flags & FPF_PROPORTIONAL ? 1 : t->font->tf_XSize);
        tag(&u[2], TAG_DONE, 0);
        s.MethodID = OM_SET;
        s.ops_AttrList = u;
        s.ops_GInfo = NULL;
        CL_DoSuperMethodA(cl, o, (Msg)&s);
        return (ULONG)o;
    }

    t = INST_DATA(cl, o);
    switch (msg->MethodID)
    {
        case OM_DISPOSE:
            if (t->font)
                CloseFont(t->font);
            if (t->buf)
                FreeVec(t->buf);
            if (t->word)
                FreeVec(t->word);
            break;

        case OM_GET:
            if (get_attr(t, ((struct opGet *)msg)->opg_AttrID, ((struct opGet *)msg)->opg_Storage))
                return TRUE;
            break;

        case OM_SET:
        case OM_UPDATE:
        {
            struct GadgetInfo *gi = ((struct opSet *)msg)->ops_GInfo;
            struct DTSpecialInfo *si = special(o);
            LONG x = si->si_TopHoriz, y = si->si_TopVert;

            CL_DoSuperMethodA(cl, o, msg);
            set_attrs(t, ((struct opSet *)msg)->ops_AttrList, FALSE);
            if (x != si->si_TopHoriz || y != si->si_TopVert)
            {
                if (!t->marking)
                    unmark(t, o, NULL);
                redraw(t, o, gi, ALL_ROWS);
            }
            else if (!t->drawn && has_sizes(((struct opSet *)msg)->ops_AttrList))
                redraw(t, o, gi, ALL_ROWS);
            return 0;
        }

        case GM_HITTEST:
            return GMR_GADGETHIT;

        case GM_GOACTIVE:
            return go_active(t, o, (struct gpInput *)msg);

        case GM_HANDLEINPUT:
            return handle_input(cl, t, o, (struct gpInput *)msg);

        case GM_GOINACTIVE:
            go_inactive(t, o, ((struct gpGoInactive *)msg)->gpgi_GInfo);
            return 0;

        case GM_RENDER:
            render(t, o, ((struct gpRender *)msg)->gpr_RPort, ALL_ROWS);
            return 0;

        case DTM_SELECT:                /* does nothing on 3.1 either */
            return 0;

        case DTM_CLEARSELECTED:
            unmark(t, o, ((struct dtGeneral *)msg)->dtg_GInfo);
            return 0;

        case DTM_COPY:
            return copy(t);

        case DTM_WRITE:
        {
            struct dtWrite *w = (struct dtWrite *)msg;
            return save(t, w->dtw_FileHandle, w->dtw_Mode);
        }

        case DTM_PRINT:
            LXA_UNIMPLEMENTED("datatypes", "PrintDTObjectA", "stub: no printing (Phase 253)");
            return 0;
    }
    return CL_DoSuperMethodA(cl, o, msg);
}
