/*
 * lxa - picture.datatype: the superclass of all still pictures.
 *
 * Part of lxa. Licensed under the MIT License.
 *
 * A subclass fills in the BitMapHeader, the number of colours, the colours
 * and the display mode, and delivers the picture as PDTA_BitMap (or, lxa's
 * own classes, when it is asked: LXA_PDTM_DECODE).  The layout makes a copy
 * of it for the screen, PDTA_DestBitMap, with the picture's colours
 * exchanged for shared pens of that screen; only colours the picture really
 * uses get a pen.  Behaviour: probes datatypes/picture, formats, deep and
 * window.
 */
#include <graphics/gfxbase.h>
#include <graphics/displayinfo.h>
#include <graphics/view.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <intuition/icclass.h>
#include <libraries/iffparse.h>
#include <clib/iffparse_protos.h>
#include <clib/dos_protos.h>
#include <clib/datatypes_protos.h>
#include <inline/iffparse.h>
#include <inline/dos.h>
#include <inline/datatypes.h>

#include "../gadgets/classlib.h"
#include "dtpriv.h"

#define ID_ILBM MAKE_ID('I','L','B','M')
#define ID_BMHD MAKE_ID('B','M','H','D')
#define ID_CMAP MAKE_ID('C','M','A','P')
#define ID_CAMG MAKE_ID('C','A','M','G')
#define ID_BODY MAKE_ID('B','O','D','Y')

struct Pic
{
    struct BitMapHeader   bmh;
    ULONG                 mode;
    Point                 grab;
    ULONG                 numcolors, numalloc;
    struct ColorRegister *regs;         /* one block: regs, cregs, gregs, table, table2, pens */
    ULONG                *cregs, *gregs;
    UBYTE                *table, *table2, *pens;
    ULONG                 blocksize;
    struct BitMap        *src;          /* PDTA_BitMap of a subclass */
    struct BitMap        *dest;         /* for the screen */
    struct ColorMap      *pencm;        /* where the pens come from */
    struct ColorMap      *cm;           /* the picture's own colours, for DTM_FRAMEBOX */
    struct Screen        *screen;       /* PDTA_Screen */
    struct Screen        *laid;         /* the screen dest was made for */
    ULONG                 precision;
    UBYTE                 remap, freesrc, busy;
};

const char  classlib_LibName[]    = "picture.datatype";
const char  classlib_LibID[]      = "picture 40.1 (31.12.2026)\r\n";
const UWORD classlib_Version      = 40;
const UWORD classlib_Revision     = 1;
const char  classlib_SuperClass[] = DATATYPESCLASS;
const UWORD classlib_InstSize     = sizeof(struct Pic);

struct DosLibrary *DOSBase = NULL;
struct Library    *IFFParseBase = NULL;
struct Library    *DataTypesBase = NULL;

static Class *pic_engine(register struct ClassLibBase *base __asm("a6"))
{
    return base->cb_Class;
}

APTR classlib_FuncTab[] =
{
    (APTR)classlib_Open,
    (APTR)classlib_Close,
    (APTR)classlib_Expunge,
    (APTR)classlib_ExtFunc,
    (APTR)pic_engine,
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
    if (DataTypesBase) CloseLibrary(DataTypesBase);
    if (IFFParseBase)  CloseLibrary(IFFParseBase);
    if (DOSBase)       CloseLibrary((struct Library *)DOSBase);
    DataTypesBase = IFFParseBase = NULL;
    DOSBase = NULL;
}

static ULONG pic_methods[] =
{
    OM_NEW, OM_GET, OM_SET, OM_UPDATE, OM_DISPOSE, GM_LAYOUT, GM_HITTEST, GM_GOACTIVE, GM_HANDLEINPUT, GM_RENDER,
    DTM_FRAMEBOX, DTM_SELECT, DTM_CLEARSELECTED, DTM_COPY, DTM_PRINT, DTM_WRITE, ~0UL
};

static void tag(struct TagItem *t, ULONG id, ULONG data)
{
    t->ti_Tag = id;
    t->ti_Data = data;
}

static ULONG get1(Object *o, ULONG id)
{
    ULONG v = 0;
    struct TagItem t[2];
    tag(&t[0], id, (ULONG)&v);
    tag(&t[1], TAG_DONE, 0);
    GetDTAttrsA(o, t);
    return v;
}

/* ---- colours ------------------------------------------------------------- */

static BOOL alloc_colors(struct Pic *p, ULONG n)
{
    ULONG size;
    UBYTE *m;

    if (n > 256) n = 256;
    if (n == p->numcolors)
        return TRUE;
    size = n * (2 * 3 * sizeof(ULONG) + 3 + 3);
    m = n ? AllocMem(size, MEMF_PUBLIC | MEMF_CLEAR) : NULL;
    if (n && !m)
        return FALSE;
    if (p->regs)
        FreeMem(p->cregs, p->blocksize);
    p->numcolors = n;
    p->blocksize = size;
    p->cregs  = (ULONG *)m;
    p->gregs  = m ? p->cregs + 3 * n : NULL;
    p->regs   = m ? (struct ColorRegister *)(m + 24 * n) : NULL;
    p->table  = m ? m + 27 * n : NULL;
    p->table2 = m ? p->table + n : NULL;
    p->pens   = m ? p->table2 + n : NULL;
    return TRUE;
}

/* is there still a screen with this ColorMap?  (A program may close it
 * before it disposes of the object.) */
static BOOL colormap_exists(struct ColorMap *cm)
{
    ULONG lock = LockIBase(0);
    struct Screen *s = ((struct IntuitionBase *)IntuitionBase)->FirstScreen;

    while (s && s->ViewPort.ColorMap != cm)
        s = s->NextScreen;
    UnlockIBase(lock);
    return s != NULL;
}

static void free_dest(struct Pic *p)
{
    if (p->pencm && colormap_exists(p->pencm))
        while (p->numalloc)
            ReleasePen(p->pencm, p->pens[--p->numalloc]);
    p->numalloc = 0;
    p->pencm = NULL;
    if (p->dest)
    {
        WaitBlit();
        FreeBitMap(p->dest);
    }
    p->dest = NULL;
    p->laid = NULL;
}

static LONG square(LONG v)
{
    return v * v;
}

/* a pen of the screen for every colour the picture uses */
static void obtain_pens(struct Pic *p, struct ColorMap *cm, const UBYTE *used)
{
    struct TagItem t[2];
    ULONG i, j;

    tag(&t[0], OBP_Precision, p->precision);
    tag(&t[1], TAG_DONE, 0);
    p->pencm = cm;
    for (i = 0; i < p->numcolors; i++)
    {
        ULONG *c = p->cregs + 3 * i;
        LONG pen;

        if (!used[i])
            continue;
        if ((pen = ObtainBestPenA(cm, c[0], c[1], c[2], t)) >= 0)
            p->pens[p->numalloc++] = pen;
        else
            pen = FindColor(cm, c[0], c[1], c[2], -1);
        p->table[i] = p->table2[i] = pen;
        GetRGB32(cm, pen, 1, p->gregs + 3 * i);
    }
    /* table2 also has an answer for the others: the nearest one in use */
    for (i = 0; i < p->numcolors; i++)
        if (!used[i])
        {
            LONG best = 0x7fffffff;
            for (j = 0; j < p->numcolors; j++)
                if (used[j])
                {
                    LONG e = square((LONG)p->regs[i].red - p->regs[j].red) + square((LONG)p->regs[i].green - p->regs[j].green) +
                             square((LONG)p->regs[i].blue - p->regs[j].blue);
                    if (e < best)
                    {
                        best = e;
                        p->table2[i] = p->table[j];
                    }
                }
        }
}

/* ---- planes <-> pixels ----------------------------------------------------- */

static const ULONG spread[16] =
{
    0x00000000, 0x00000001, 0x00000100, 0x00000101, 0x00010000, 0x00010001, 0x00010100, 0x00010101,
    0x01000000, 0x01000001, 0x01000100, 0x01000101, 0x01010000, 0x01010001, 0x01010100, 0x01010101
};

/* row y of a planar bitmap, one byte per pixel, groups of 8 pixels */
static void read_row(struct BitMap *bm, LONG y, LONG depth, ULONG *out, LONG bytes)
{
    LONG x, p;

    for (x = 0; x < 2 * bytes; x++)
        out[x] = 0;
    for (p = 0; p < depth; p++)
    {
        const UBYTE *s = (UBYTE *)bm->Planes[p] + y * bm->BytesPerRow;
        ULONG *d = out;
        for (x = bytes; x > 0; x--)
        {
            UBYTE b = *s++;
            if (b)
            {
                d[0] |= spread[b >> 4] << p;
                d[1] |= spread[b & 15] << p;
            }
            d += 2;
        }
    }
}

static void write_row(struct BitMap *bm, LONG y, LONG depth, const ULONG *in, LONG bytes)
{
    LONG x, p;

    for (p = 0; p < depth; p++)
    {
        UBYTE *d = (UBYTE *)bm->Planes[p] + y * bm->BytesPerRow;
        const ULONG *s = in;
        for (x = bytes; x > 0; x--)
        {
            ULONG a = (*s++ >> p) & 0x01010101, b = (*s++ >> p) & 0x01010101;
            a |= a >> 7;
            b |= b >> 7;
            *d++ = ((a >> 14 & 12) | (a & 3)) << 4 | (b >> 14 & 12) | (b & 3);
        }
    }
}

/* the picture for a screen: dest, with the screen's pens if it is remapped */
static BOOL make_dest(struct Pic *p, struct BitMap *src, struct Screen *s)
{
    struct BitMap *friend = s->RastPort.BitMap, *bm;
    LONG w = p->bmh.bmh_Width, h = p->bmh.bmh_Height, bytes = (w + 7) >> 3, x, y;
    LONG sdepth = GetBitMapAttr(src, BMA_DEPTH), ddepth = GetBitMapAttr(friend, BMA_DEPTH);
    UBYTE map[256], used[256];
    ULONG *row;
    BOOL planar;

    if (sdepth > 8)
        sdepth = 8;
    if (ddepth < sdepth)
        ddepth = sdepth;
    if (!(row = AllocMem(8 * bytes, MEMF_PUBLIC)))
        return FALSE;
    if (!(bm = AllocBitMap(w, h, ddepth, BMF_CLEAR, friend)))
    {
        FreeMem(row, 8 * bytes);
        return FALSE;
    }
    WaitBlit();
    for (x = 0; x < 256; x++)
    {
        map[x] = x;
        used[x] = 0;
    }
    if (p->remap && p->numcolors)
    {
        for (y = 0; y < h; y++)
        {
            const UBYTE *c = (UBYTE *)row;
            read_row(src, y, sdepth, row, bytes);
            for (x = w; x > 0; x--)
                used[*c++] = 1;
        }
        obtain_pens(p, s->ViewPort.ColorMap, used);
        for (x = 0; x < 256; x++)
            map[x] = x < (LONG)p->numcolors ? p->table[x] : 0;
    }
    planar = (GetBitMapAttr(bm, BMA_FLAGS) & BMF_STANDARD) != 0;
    for (y = 0; y < h; y++)
    {
        UBYTE *c = (UBYTE *)row;
        read_row(src, y, sdepth, row, bytes);
        for (x = w; x > 0; x--, c++)
            *c = map[*c];
        for (x = (bytes << 3) - w; x > 0; x--)
            *c++ = 0;
        if (planar)
            write_row(bm, y, ddepth > 8 ? 8 : ddepth, row, bytes);
        else
        {
            struct RastPort rp;
            InitRastPort(&rp);
            rp.BitMap = bm;
            WriteChunkyPixels(&rp, 0, y, w - 1, y, (UBYTE *)row, bytes << 3);
        }
    }
    FreeMem(row, 8 * bytes);
    p->dest = bm;
    p->laid = s;
    return TRUE;
}

/* the picture itself; *fresh when the caller has to free it */
static struct BitMap *get_source(struct Pic *p, Object *o, BOOL *fresh)
{
    struct lxaDecode m;

    *fresh = FALSE;
    if (p->src)
        return p->src;
    m.MethodID = LXA_PDTM_DECODE;
    m.bm = NULL;
    CL_DoMethodA(o, (Msg)&m);
    *fresh = m.bm != NULL;
    return m.bm;
}

/* ---- layout -------------------------------------------------------------- */

static void set_totals(Class *cl, struct Pic *p, Object *o)
{
    struct TagItem t[3];
    struct opSet m;

    tag(&t[0], DTA_TotalVert, p->bmh.bmh_Height);
    tag(&t[1], DTA_TotalHoriz, p->bmh.bmh_Width);
    tag(&t[2], TAG_DONE, 0);
    m.MethodID = OM_SET;
    m.ops_AttrList = t;
    m.ops_GInfo = NULL;
    CL_DoSuperMethodA(cl, o, (Msg)&m);
}

/* 2 as on 3.1; 1 when the picture could not be made */
static ULONG layout(Class *cl, struct Pic *p, Object *o, struct GadgetInfo *gi)
{
    struct Screen *s = p->screen ? p->screen : gi ? gi->gi_Screen : NULL;
    ULONG result = 2;

    set_totals(cl, p, o);
    if (s && p->bmh.bmh_Width && !(p->dest && p->laid == s))
    {
        struct BitMap *src;
        BOOL fresh;

        free_dest(p);
        if ((src = get_source(p, o, &fresh)))
        {
            if (!make_dest(p, src, s))
            {
                SetIoErr(ERROR_NO_FREE_STORE);
                result = 1;
            }
            else if (p->freesrc && !fresh)
            {
                FreeBitMap(p->src);
                p->src = NULL;
            }
            if (fresh)
                FreeBitMap(src);
        }
        else
            result = 1;
    }
    return result;
}

static void notify(Object *o, struct GadgetInfo *gi, struct TagItem *t)
{
    if (gi)
        classlib_Notify(o, gi, t, FALSE);
}

static ULONG async_layout(Class *cl, struct Pic *p, Object *o, struct gpLayout *msg)
{
    struct GadgetInfo *gi = msg->gpl_GInfo;
    ULONG id = ((struct Gadget *)o)->GadgetID, r, title;
    struct TagItem t[11];
    LONG err;

    tag(&t[0], DTA_Data, 0);
    tag(&t[1], TAG_DONE, 0);
    notify(o, gi, t);
    SetIoErr(0);
    r = layout(cl, p, o, gi);
    err = r == 1 ? IoErr() : 0;
    p->busy = FALSE;

    if (!(title = get1(o, DTA_ObjName)))
        title = get1(o, DTA_SourceType) == DTST_CLIPBOARD ? 0 : get1(o, DTA_Name);
    tag(&t[0], GA_ID, id);
    tag(&t[1], DTA_NominalVert, get1(o, DTA_NominalVert));
    tag(&t[2], DTA_NominalHoriz, get1(o, DTA_NominalHoriz));
    tag(&t[3], DTA_ErrorLevel, r == 1 ? RETURN_FAIL : 0);
    tag(&t[4], DTA_ErrorNumber, err);
    tag(&t[5], DTA_Title, title);
    tag(&t[6], TAG_DONE, 0);
    notify(o, gi, t);

    tag(&t[1], DTA_Data, (ULONG)p->dest);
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

/* ---- drawing ------------------------------------------------------------- */

static void render(struct Pic *p, Object *o, struct RastPort *rp)
{
    struct IBox *b = (struct IBox *)get1(o, DTA_Domain);
    LONG x = get1(o, DTA_TopHoriz) * get1(o, DTA_HorizUnit), y = get1(o, DTA_TopVert) * get1(o, DTA_VertUnit);
    LONG w = p->bmh.bmh_Width - x, h = p->bmh.bmh_Height - y;

    if (!b || !rp || !p->dest || p->busy)
        return;
    if (w > b->Width)  w = b->Width;
    if (h > b->Height) h = b->Height;
    if (w > 0 && h > 0)         /* around a small picture nothing is drawn */
        BltBitMapRastPort(p->dest, x, y, rp, b->Left, b->Top, w, h, 0xc0);
}

static ULONG frame_box(struct Pic *p, Object *o)
{
    struct FrameInfo *fi = (struct FrameInfo *)get1(o, DTA_FrameInfo);
    struct DisplayInfo di;

    if (!fi)
        return 0;
    if (GetDisplayInfoData(NULL, (UBYTE *)&di, sizeof(di), DTAG_DISP, p->mode) >= 48)
    {
        fi->fri_PropertyFlags = di.PropertyFlags;
        fi->fri_Resolution = di.Resolution;
        fi->fri_RedBits = di.RedBits;
        fi->fri_GreenBits = di.GreenBits;
        fi->fri_BlueBits = di.BlueBits;
    }
    fi->fri_Dimensions.Width = (p->bmh.bmh_Width + 63) & ~63;
    fi->fri_Dimensions.Height = p->bmh.bmh_Height;
    fi->fri_Dimensions.Depth = p->bmh.bmh_Depth;
    fi->fri_Screen = NULL;
    fi->fri_Flags = 0;
    if (!p->cm && p->numcolors && (p->cm = GetColorMap(p->numcolors)))
    {
        ULONG i;
        for (i = 0; i < p->numcolors; i++)
            SetRGB32CM(p->cm, i, p->cregs[3 * i], p->cregs[3 * i + 1], p->cregs[3 * i + 2]);
    }
    fi->fri_ColorMap = p->cm;
    return 1;
}

/* ---- saving -------------------------------------------------------------- */

/* ByteRun1: runs of two or more at the start of a packet, inside a literal
 * only of three or more */
static LONG pack_row(const UBYTE *s, LONG n, UBYTE *out)
{
    UBYTE *o = out;
    LONG i = 0, j;

    while (i < n)
    {
        for (j = i + 1; j < n && s[j] == s[i] && j - i < 128; j++) ;
        if (j - i >= 2)
        {
            *o++ = 257 - (j - i);
            *o++ = s[i];
        }
        else
        {
            for (; j < n && j - i < 128; j++)
                if (j + 2 < n && s[j] == s[j + 1] && s[j] == s[j + 2])
                    break;
            *o++ = j - i - 1;
            for (; i < j; i++)
                *o++ = s[i];
        }
        i = j;
    }
    return o - out;
}

static BOOL put(struct IFFHandle *iff, ULONG id, const void *data, LONG len)
{
    return !PushChunk(iff, ID_ILBM, id, len) && WriteChunkBytes(iff, (APTR)data, len) == len && !PopChunk(iff);
}

static BOOL write_ilbm(struct Pic *p, Object *o, struct IFFHandle *iff)
{
    struct BitMapHeader bmh = p->bmh;
    char *name = (char *)get1(o, DTA_ObjName);
    struct BitMap *bm;
    UBYTE *buf;
    BOOL fresh, ok;
    LONG n = 0, y, pl, bytes = ((bmh.bmh_Width + 15) >> 4) * 2;

    if (!(bm = get_source(p, o, &fresh)))
        return FALSE;
    if (!name && get1(o, DTA_SourceType) != DTST_CLIPBOARD)
        name = (char *)get1(o, DTA_Name);
    if (name)
        while (name[n])
            n++;
    bmh.bmh_Left = bmh.bmh_Top = 0;
    bmh.bmh_Masking = mskNone;
    bmh.bmh_Compression = cmpByteRun1;
    bmh.bmh_Pad = 0;

    buf = AllocMem(2 * bytes + 8, MEMF_PUBLIC);
    ok = buf && !PushChunk(iff, ID_ILBM, ID_FORM, IFFSIZE_UNKNOWN);
    if (ok && n)
        ok = put(iff, ID_NAME, name, n + 1);
    ok = ok && put(iff, ID_BMHD, &bmh, sizeof(bmh)) && put(iff, ID_CAMG, &p->mode, 4) &&
         put(iff, ID_CMAP, p->regs, 3 * p->numcolors) && !PushChunk(iff, ID_ILBM, ID_BODY, IFFSIZE_UNKNOWN);
    WaitBlit();
    for (y = 0; ok && y < bmh.bmh_Height; y++)
        for (pl = 0; ok && pl < bmh.bmh_Depth; pl++)
        {
            n = pack_row((UBYTE *)bm->Planes[pl] + y * bm->BytesPerRow, bytes, buf);
            ok = WriteChunkBytes(iff, buf, n) == n;
        }
    ok = ok && !PopChunk(iff) && !PopChunk(iff);
    if (buf)
        FreeMem(buf, 2 * bytes + 8);
    if (fresh)
        FreeBitMap(bm);
    return ok;
}

static ULONG save(struct Pic *p, Object *o, BPTR fh)
{
    struct IFFHandle *iff = AllocIFF();
    BOOL ok = FALSE;

    if (!iff)
        return 0;
    iff->iff_Stream = (ULONG)fh;
    InitIFFasDOS(iff);
    if (!OpenIFF(iff, IFFF_WRITE))
    {
        ok = write_ilbm(p, o, iff);
        CloseIFF(iff);
    }
    FreeIFF(iff);
    return ok;
}

static ULONG copy(struct Pic *p, Object *o)
{
    struct IFFHandle *iff = AllocIFF();
    BOOL ok = FALSE;

    if (!iff)
        return 0;
    if ((iff->iff_Stream = (ULONG)OpenClipboard(0)))
    {
        InitIFFasClip(iff);
        if (!OpenIFF(iff, IFFF_WRITE))
        {
            ok = write_ilbm(p, o, iff);
            CloseIFF(iff);
        }
        CloseClipboard((struct ClipboardHandle *)iff->iff_Stream);
    }
    FreeIFF(iff);
    return ok;
}

/* ---- the class ----------------------------------------------------------- */

static void set_attrs(struct Pic *p, struct TagItem *tags)
{
    struct TagItem *t, *state = tags;

    while ((t = NextTagItem(&state)))
        switch (t->ti_Tag)
        {
            case PDTA_ModeID:           p->mode = t->ti_Data; break;
            case PDTA_NumColors:        alloc_colors(p, t->ti_Data); break;
            case PDTA_Remap:            p->remap = t->ti_Data != 0; break;
            case PDTA_Screen:           p->screen = (struct Screen *)t->ti_Data; break;
            case PDTA_FreeSourceBitMap: p->freesrc = t->ti_Data != 0; break;
            case OBP_Precision:         p->precision = t->ti_Data; break;
            case PDTA_Grab:             if (t->ti_Data) p->grab = *(Point *)t->ti_Data; break;
            case PDTA_BitMapHeader:     if (t->ti_Data) p->bmh = *(struct BitMapHeader *)t->ti_Data; break;
            case PDTA_BitMap:
                if (p->src && p->src != (struct BitMap *)t->ti_Data)
                    FreeBitMap(p->src);
                p->src = (struct BitMap *)t->ti_Data;
                free_dest(p);
                break;
        }
}

static BOOL get_attr(struct Pic *p, ULONG id, ULONG *v)
{
    switch (id)
    {
        case DTA_Methods:         *v = (ULONG)pic_methods; return TRUE;
        case PDTA_ModeID:         *v = p->mode; return TRUE;
        case PDTA_BitMapHeader:   *v = (ULONG)&p->bmh; return TRUE;
        case PDTA_BitMap:
        case PDTA_ClassBitMap:    *v = (ULONG)(p->src ? p->src : p->dest); return TRUE;
        case PDTA_DestBitMap:     *v = (ULONG)p->dest; return TRUE;
        case PDTA_ColorRegisters: *v = (ULONG)p->regs; return TRUE;
        case PDTA_CRegs:          *v = (ULONG)p->cregs; return TRUE;
        case PDTA_GRegs:          *v = (ULONG)p->gregs; return TRUE;
        case PDTA_ColorTable:     *v = (ULONG)p->table; return TRUE;
        case PDTA_ColorTable2:    *v = (ULONG)p->table2; return TRUE;
        case PDTA_Allocated:      *v = (ULONG)p->pens; return TRUE;
        case PDTA_NumColors:      *v = p->numcolors; return TRUE;
        case PDTA_NumAlloc:       *v = p->numalloc; return TRUE;
        case PDTA_Grab:           *v = (ULONG)&p->grab; return TRUE;
    }
    return FALSE;
}

ULONG classlib_Dispatcher(register Class *cl __asm("a0"), register Object *o __asm("a2"),
                          register Msg msg __asm("a1"))
{
    struct Pic *p;

    if (msg->MethodID == OM_NEW)
    {
        UBYTE *z;
        ULONG i;

        if (!(o = (Object *)CL_DoSuperMethodA(cl, o, msg)))
            return 0;
        p = INST_DATA(cl, o);
        for (z = (UBYTE *)p, i = 0; i < sizeof(*p); i++)
            z[i] = 0;
        p->mode = INVALID_ID;
        p->remap = TRUE;
        p->precision = PRECISION_IMAGE;
        set_attrs(p, ((struct opSet *)msg)->ops_AttrList);
        return (ULONG)o;
    }

    p = INST_DATA(cl, o);
    switch (msg->MethodID)
    {
        case OM_DISPOSE:
            free_dest(p);
            if (p->src)
                FreeBitMap(p->src);
            if (p->cm)
                FreeColorMap(p->cm);
            if (p->cregs)
                FreeMem(p->cregs, p->blocksize);
            break;

        case OM_GET:
            if (get_attr(p, ((struct opGet *)msg)->opg_AttrID, ((struct opGet *)msg)->opg_Storage))
                return TRUE;
            break;

        case OM_SET:
        case OM_UPDATE:
        {
            struct GadgetInfo *gi = ((struct opSet *)msg)->ops_GInfo;
            ULONG x = get1(o, DTA_TopHoriz), y = get1(o, DTA_TopVert);

            CL_DoSuperMethodA(cl, o, msg);
            set_attrs(p, ((struct opSet *)msg)->ops_AttrList);
            /* a scrolled picture draws itself and reports no refresh */
            if (gi && gi->gi_Window && (x != get1(o, DTA_TopHoriz) || y != get1(o, DTA_TopVert)))
                classlib_Render(o, gi, GREDRAW_UPDATE);
            return 0;
        }

        case GM_LAYOUT:
        {
            struct gpLayout *l = (struct gpLayout *)msg;
            struct TagItem t[3];

            CL_DoSuperMethodA(cl, o, msg);
            set_totals(cl, p, o);
            tag(&t[0], GA_ID, ((struct Gadget *)o)->GadgetID);
            tag(&t[1], DTA_Busy, TRUE);
            tag(&t[2], TAG_DONE, 0);
            notify(o, l->gpl_GInfo, t);
            if (!p->dest)
                p->busy = TRUE;
            return DoAsyncLayout(o, l);
        }

        case DTM_PROCLAYOUT:
            CL_DoSuperMethodA(cl, o, msg);
            return layout(cl, p, o, ((struct gpLayout *)msg)->gpl_GInfo);

        case DTM_ASYNCLAYOUT:
            CL_DoSuperMethodA(cl, o, msg);
            return async_layout(cl, p, o, (struct gpLayout *)msg);

        case GM_RENDER:
            render(p, o, ((struct gpRender *)msg)->gpr_RPort);
            return 0;

        case DTM_FRAMEBOX:
            frame_box(p, o);
            break;

        case DTM_SELECT:                /* 3.1 has no selection in pictures */
        case DTM_CLEARSELECTED:
            return 0;

        case DTM_COPY:
            return copy(p, o);

        case DTM_WRITE:
        {
            struct dtWrite *w = (struct dtWrite *)msg;
            if (w->dtw_Mode != DTWM_IFF)
                return 0;
            return w->dtw_FileHandle ? save(p, o, w->dtw_FileHandle) : TRUE;
        }

        case DTM_PRINT:
            LXA_UNIMPLEMENTED("datatypes", "PrintDTObjectA", "stub: no printing (Phase 253)");
            return 0;
    }
    return CL_DoSuperMethodA(cl, o, msg);
}
