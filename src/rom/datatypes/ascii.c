/*
 * lxa - ascii.datatype: plain text, with ANSI escape sequences for styles
 * and colours, for text.datatype.
 *
 * Part of lxa. Licensed under the MIT License.
 *
 * The layout makes a list of struct Line of the text: one for every piece
 * that has one style, LNF_LF on the last of a line.  The rules (tabs, what
 * ends a piece, which sequences count, where TDTA_WordWrap breaks) are
 * 3.1's, see the probes datatypes/text and textwrap.  One difference is
 * deliberate: when 3.1 breaks a word that is longer than a line, and after
 * most tabs in wrapped text, it loses a letter.  lxa keeps the text.
 */
#include <datatypes/textclass.h>
#include <clib/dos_protos.h>
#include <clib/datatypes_protos.h>
#include <inline/dos.h>
#include <inline/datatypes.h>

#include "../gadgets/classlib.h"
#include "dtpriv.h"

#define BLOCK_LINES 64

struct Block
{
    struct Block *next;
    LONG          used;
    struct Line   line[BLOCK_LINES];
};

struct Ascii
{
    struct Block *blocks;
};

const char  classlib_LibName[]    = "ascii.datatype";
const char  classlib_LibID[]      = "ascii 40.1 (31.12.2026)\r\n";
const UWORD classlib_Version      = 40;
const UWORD classlib_Revision     = 1;
const char  classlib_SuperClass[] = TEXTDTCLASS;
const UWORD classlib_InstSize     = sizeof(struct Ascii);

struct DosLibrary     *DOSBase = NULL;
struct Library        *DataTypesBase = NULL;
static struct Library *TextBase = NULL;

static Class *ascii_engine(register struct ClassLibBase *base __asm("a6"))
{
    return base->cb_Class;
}

APTR classlib_FuncTab[] =
{
    (APTR)classlib_Open,
    (APTR)classlib_Close,
    (APTR)classlib_Expunge,
    (APTR)classlib_ExtFunc,
    (APTR)ascii_engine,
    (APTR)-1
};

BOOL classlib_Setup(void)
{
    DOSBase       = (struct DosLibrary *)OpenLibrary((STRPTR)"dos.library", 39);
    DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);
    TextBase      = OpenLibrary((STRPTR)"datatypes/text.datatype", 39);
    return DOSBase && DataTypesBase && TextBase;
}

void classlib_Cleanup(void)
{
    if (TextBase)      CloseLibrary(TextBase);
    if (DataTypesBase) CloseLibrary(DataTypesBase);
    if (DOSBase)       CloseLibrary((struct Library *)DOSBase);
    TextBase = DataTypesBase = NULL;
    DOSBase = NULL;
}

/* ---- the layout ---------------------------------------------------------- */

struct Layout
{
    const UBYTE  *buf;
    struct List   list;
    struct Block *blocks;
    BOOL          nomem;
    UBYTE         width[256];
    LONG          unit;
    LONG          start;        /* of the piece */
    LONG          x, w;         /* its left edge and width */
    LONG          ital;         /* pixels of x that come from italics */
    LONG          rows, max;
    struct Line  *last;         /* of this line; NULL at its beginning */
    UBYTE         fg, bg, style;
    BOOL          reverse;
};

static void piece(struct Layout *l, LONG end, LONG w, BOOL lf)
{
    struct Block *b = l->blocks;
    struct Line *n;

    if (!b || b->used == BLOCK_LINES)
    {
        if (!(b = AllocVec(sizeof(*b), MEMF_PUBLIC | MEMF_CLEAR)))
        {
            l->nomem = TRUE;
            return;
        }
        b->next = l->blocks;
        l->blocks = b;
    }
    n = &b->line[b->used++];
    n->ln_Text    = (STRPTR)l->buf + l->start;
    n->ln_TextLen = end - l->start;
    n->ln_XOffset = l->x;
    n->ln_Width   = w;
    n->ln_Flags   = lf ? LNF_LF : 0;
    n->ln_FgPen   = l->fg;
    n->ln_BgPen   = l->bg;
    n->ln_Style   = l->style;
    AddTail(&l->list, (struct Node *)n);
    l->last = lf ? NULL : n;
    l->x += w;
    l->w = 0;
}

static void new_row(struct Layout *l, LONG start)
{
    l->rows++;
    l->start = start;
    l->x = l->w = l->ital = 0;
    l->last = NULL;
}

static void widest(struct Layout *l)
{
    LONG u = (l->x + l->w - l->ital) / l->unit;
    if (u > l->max)
        l->max = u;
}

/* the parameters of a sequence that ends with 'm' */
static void graphics_rendition(struct Layout *l, const WORD *par, LONG n)
{
    LONG i;

    for (i = 0; i < n; i++)
    {
        WORD p = par[i];
        if (p == 0)
        {
            l->fg = 1;
            l->bg = 0;
            l->style = 0;
            l->reverse = FALSE;
        }
        else if (p == 1)  l->style |= FSF_BOLD;
        else if (p == 3)  l->style |= FSF_ITALIC;
        else if (p == 4)  l->style |= FSF_UNDERLINED;
        else if (p == 7)
        {
            UBYTE x = l->fg;
            l->fg = l->bg;
            l->bg = x;
            l->reverse = TRUE;
        }
        else if (p == 22) l->style &= ~FSF_BOLD;
        else if (p == 23) l->style &= ~FSF_ITALIC;
        else if (p == 24) l->style &= ~FSF_UNDERLINED;
        else if (p >= 30 && p <= 37) { if (l->reverse) l->bg = p - 30; else l->fg = p - 30; }
        else if (p >= 40 && p <= 47) { if (l->reverse) l->fg = p - 40; else l->bg = p - 40; }
    }
}

/* returns the position behind the sequence, -1 if the text ends in it */
static LONG sequence(struct Layout *l, LONG i, LONG len)
{
    WORD par[16], v = 0;
    LONG n = 0;
    BOOL digits = FALSE, any = FALSE;

    if (l->buf[i++] == 27)
    {
        if (i >= len)
            return -1;
        if (l->buf[i++] != '[')
            return i;
    }
    for (; i < len; i++)
    {
        UBYTE c = l->buf[i];
        if (c >= '0' && c <= '9')
        {
            v = v * 10 + c - '0';
            digits = any = TRUE;
            continue;
        }
        if (digits && n < 16)
            par[n++] = v;
        v = 0;
        digits = FALSE;
        if (c == ';')
        {
            any = TRUE;
            continue;
        }
        if (c == 'm')
        {
            if (!any)
                par[n++] = 0;
            graphics_rendition(l, par, n);
        }
        return i + 1;
    }
    return -1;
}

static BOOL do_lines(struct Layout *l, struct TextFont *f, LONG len, LONG maxw, BOOL wrap)
{
    LONG i, space = -1, spacew = 0, slant = f->tf_XSize / 3, tab = 8 * f->tf_XSize;

    for (i = 0; i < len && !l->nomem; )
    {
        UBYTE c = l->buf[i];

        if (c == '\n' || c == '\f')
        {
            widest(l);
            piece(l, i, l->w, TRUE);
            new_row(l, ++i);
            space = -1;
        }
        else if (c == '\t')
        {
            LONG to;
            if (i > l->start)
                piece(l, i, l->w, FALSE);
            to = ((l->x - l->ital) / tab + 1) * tab + l->ital;
            if (wrap && to >= maxw)
            {
                if (l->last)
                    l->last->ln_Flags |= LNF_LF;
                else
                    piece(l, i, 0, TRUE);
                new_row(l, ++i);
            }
            else
            {
                l->x = to;
                l->start = ++i;
            }
            space = -1;
        }
        else if (c == '\r')
        {
            if (i > l->start)
                piece(l, i, l->w, FALSE);
            l->start = i;
            piece(l, i, 0, FALSE);
            l->start = ++i;
            space = -1;
        }
        else if (c == 27 || c == 0x9b)
        {
            piece(l, i, l->w, FALSE);
            if ((i = sequence(l, i, len)) < 0)
                return FALSE;
            l->start = i;
            space = -1;
        }
        else
        {
            LONG cw = l->width[c];

            if (i == l->start && (l->style & FSF_ITALIC))
            {
                l->x += slant;
                l->ital += slant;
            }
            if (wrap && l->x + l->w + cw > maxw && (i > l->start || l->last || l->x > l->ital))
            {
                widest(l);
                if (space >= 0)         /* at the last space of this piece */
                {
                    LONG rest = l->w - spacew - l->width[' '];
                    piece(l, space, spacew, TRUE);
                    new_row(l, space + 1);
                    if (i > l->start && (l->style & FSF_ITALIC))
                        l->x = l->ital = slant;
                    l->w = rest;
                }
                else
                {
                    piece(l, i, l->w, TRUE);
                    new_row(l, c == ' ' ? ++i : i);
                }
                space = -1;
                continue;               /* the character again */
            }
            if (c == ' ')
            {
                space = i;
                spacew = l->w;
            }
            l->w += cw;
            i++;
        }
    }
    widest(l);
    piece(l, len, l->w, TRUE);
    l->rows++;
    return TRUE;
}

static void free_blocks(struct Block *b)
{
    while (b)
    {
        struct Block *n = b->next;
        FreeVec(b);
        b = n;
    }
}

static ULONG layout(Class *cl, Object *o)
{
    struct Ascii *a = INST_DATA(cl, o);
    struct TextFont *f = (struct TextFont *)get1(o, DTA_TextFont);
    struct List *list = (struct List *)get1(o, TDTA_LineList);
    struct IBox *box = (struct IBox *)get1(o, DTA_Domain);
    struct DTSpecialInfo *si = (struct DTSpecialInfo *)((struct Gadget *)o)->SpecialInfo;
    struct Layout *l;
    struct TagItem t[7];
    struct opSet s;
    LONG i, n, len;

    if (!f || !list || !box || !(l = AllocVec(sizeof(*l), MEMF_PUBLIC | MEMF_CLEAR)))
    {
        SetIoErr(ERROR_NO_FREE_STORE);
        return 0;
    }
    l->buf = (const UBYTE *)get1(o, TDTA_Buffer);
    len = l->buf ? get1(o, TDTA_BufferLen) : 0;
    l->list.lh_Head = (struct Node *)&l->list.lh_Tail;
    l->list.lh_TailPred = (struct Node *)&l->list.lh_Head;
    l->unit = f->tf_XSize >= 8 ? f->tf_XSize : 1;
    l->fg = 1;
    for (i = 0; i < 256; i++)
    {
        LONG w = f->tf_XSize;
        n = i < f->tf_LoChar || i > f->tf_HiChar ? f->tf_HiChar - f->tf_LoChar + 1 : i - f->tf_LoChar;
        if (f->tf_CharSpace)
            w = ((WORD *)f->tf_CharSpace)[n];
        if (f->tf_CharKern)
            w += ((WORD *)f->tf_CharKern)[n];
        l->width[i] = w;
    }
    if (!do_lines(l, f, len, box->Width, get1(o, TDTA_WordWrap)) && !l->nomem)
        ;                               /* ends within a sequence: the lines so far */
    n = l->nomem ? 0 : l->rows;

    /* the drawing of text.datatype holds the same lock */
    ObtainSemaphore(&si->si_Lock);
    list->lh_Head = (struct Node *)&list->lh_Tail;
    list->lh_TailPred = (struct Node *)&list->lh_Head;
    free_blocks(a->blocks);
    a->blocks = NULL;
    if (l->nomem)
        free_blocks(l->blocks);
    else
    {
        struct Node *x;
        while ((x = RemHead(&l->list)))
            AddTail(list, x);
        a->blocks = l->blocks;
    }
    tag(&t[0], DTA_HorizUnit, l->unit);
    tag(&t[1], DTA_VisibleVert, box->Height / (si->si_VertUnit > 0 ? si->si_VertUnit : 1));
    tag(&t[2], DTA_TotalVert, n);
    tag(&t[3], DTA_VisibleHoriz, box->Width / l->unit);
    tag(&t[4], DTA_TotalHoriz, l->max);
    tag(&t[5], TAG_DONE, 0);
    s.MethodID = OM_SET;
    s.ops_AttrList = t;
    s.ops_GInfo = NULL;
    CL_DoSuperMethodA(cl, o, (Msg)&s);
    ReleaseSemaphore(&si->si_Lock);

    if (l->nomem)
        SetIoErr(ERROR_NO_FREE_STORE);
    FreeVec(l);
    return n;
}

static ULONG async_layout(Class *cl, Object *o, struct gpLayout *msg)
{
    struct GadgetInfo *gi = msg->gpl_GInfo;
    ULONG id = ((struct Gadget *)o)->GadgetID, r, title;
    struct TagItem t[11];

    tag(&t[0], DTA_Data, 0);
    tag(&t[1], TAG_DONE, 0);
    notify(o, gi, t);
    r = layout(cl, o);

    if (!(title = get1(o, DTA_ObjName)))
        title = get1(o, DTA_SourceType) == DTST_CLIPBOARD ? 0 : get1(o, DTA_Name);
    tag(&t[0], GA_ID, id);
    tag(&t[1], DTA_Title, title);
    tag(&t[2], TAG_DONE, 0);
    notify(o, gi, t);

    tag(&t[1], DTA_Data, get1(o, TDTA_Buffer));
    tag(&t[2], DTA_TopVert, get1(o, DTA_TopVert));
    tag(&t[3], DTA_VisibleVert, get1(o, DTA_VisibleVert));
    tag(&t[4], DTA_TotalVert, get1(o, DTA_TotalVert));
    tag(&t[5], DTA_TopHoriz, get1(o, DTA_TopHoriz));
    tag(&t[6], DTA_VisibleHoriz, get1(o, DTA_VisibleHoriz));
    tag(&t[7], DTA_TotalHoriz, get1(o, DTA_TotalHoriz));
    tag(&t[8], DTA_Sync, TRUE);
    tag(&t[9], DTA_Busy, FALSE);
    tag(&t[10], TAG_DONE, 0);
    notify(o, gi, t);
    return r;
}

/* ---- the class ----------------------------------------------------------- */

ULONG classlib_Dispatcher(register Class *cl __asm("a0"), register Object *o __asm("a2"),
                          register Msg msg __asm("a1"))
{
    switch (msg->MethodID)
    {
        case OM_NEW:
            if ((o = (Object *)CL_DoSuperMethodA(cl, o, msg)))
            {
                STRPTR name = (STRPTR)get1(o, DTA_Name);
                ((struct Ascii *)INST_DATA(cl, o))->blocks = NULL;
                if (get1(o, DTA_SourceType) == DTST_FILE && name && !get1(o, DTA_ObjName))
                {
                    struct TagItem t[2];
                    struct opSet s;
                    tag(&t[0], DTA_ObjName, (ULONG)name);
                    tag(&t[1], TAG_DONE, 0);
                    s.MethodID = OM_SET;
                    s.ops_AttrList = t;
                    s.ops_GInfo = NULL;
                    CL_DoSuperMethodA(cl, o, (Msg)&s);
                }
            }
            return (ULONG)o;

        case OM_DISPOSE:
            free_blocks(((struct Ascii *)INST_DATA(cl, o))->blocks);
            break;

        case GM_LAYOUT:
        {
            struct gpLayout *l = (struct gpLayout *)msg;
            struct TagItem t[3];

            CL_DoSuperMethodA(cl, o, msg);
            tag(&t[0], GA_ID, ((struct Gadget *)o)->GadgetID);
            tag(&t[1], DTA_Busy, TRUE);
            tag(&t[2], TAG_DONE, 0);
            notify(o, l->gpl_GInfo, t);
            return DoAsyncLayout(o, l);
        }

        case DTM_PROCLAYOUT:
            CL_DoSuperMethodA(cl, o, msg);
            return layout(cl, o);

        case DTM_ASYNCLAYOUT:
            CL_DoSuperMethodA(cl, o, msg);
            return async_layout(cl, o, (struct gpLayout *)msg);
    }
    return CL_DoSuperMethodA(cl, o, msg);
}
