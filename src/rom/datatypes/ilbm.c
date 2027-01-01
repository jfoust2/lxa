/*
 * lxa - ilbm.datatype: IFF ILBM pictures for picture.datatype.
 *
 * Part of lxa. Licensed under the MIT License.
 *
 * OM_NEW reads the header, the colours, the display mode and the name; the
 * body is decoded when picture.datatype asks for it (LXA_PDTM_DECODE: at the
 * layout, when the picture is saved), so an object that is not shown costs
 * little memory.  Behaviour: probes datatypes/picture and formats.
 */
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
#define ID_GRAB MAKE_ID('G','R','A','B')
#define ID_BODY MAKE_ID('B','O','D','Y')

struct Ilbm
{
    struct IFFHandle   *iff;
    struct BitMapHeader bmh;
};

const char  classlib_LibName[]    = "ilbm.datatype";
const char  classlib_LibID[]      = "ilbm 40.1 (31.12.2026)\r\n";
const UWORD classlib_Version      = 40;
const UWORD classlib_Revision     = 1;
const char  classlib_SuperClass[] = "picture.datatype";
const UWORD classlib_InstSize     = sizeof(struct Ilbm);

struct DosLibrary     *DOSBase = NULL;
struct Library        *IFFParseBase = NULL;
struct Library        *DataTypesBase = NULL;
static struct Library *PictureBase;

static Class *ilbm_engine(register struct ClassLibBase *base __asm("a6"))
{
    return base->cb_Class;
}

APTR classlib_FuncTab[] =
{
    (APTR)classlib_Open,
    (APTR)classlib_Close,
    (APTR)classlib_Expunge,
    (APTR)classlib_ExtFunc,
    (APTR)ilbm_engine,
    (APTR)-1
};

BOOL classlib_Setup(void)
{
    DOSBase       = (struct DosLibrary *)OpenLibrary((STRPTR)"dos.library", 39);
    IFFParseBase  = OpenLibrary((STRPTR)"iffparse.library", 39);
    DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);
    PictureBase   = OpenLibrary((STRPTR)"datatypes/picture.datatype", 39);
    return DOSBase && IFFParseBase && DataTypesBase && PictureBase;
}

void classlib_Cleanup(void)
{
    if (PictureBase)   CloseLibrary(PictureBase);
    if (DataTypesBase) CloseLibrary(DataTypesBase);
    if (IFFParseBase)  CloseLibrary(IFFParseBase);
    if (DOSBase)       CloseLibrary((struct Library *)DOSBase);
    PictureBase = DataTypesBase = IFFParseBase = NULL;
    DOSBase = NULL;
}

/* the bytes of the BODY chunk, read in blocks */
struct Body
{
    struct IFFHandle *iff;
    LONG  pos, len;
    BOOL  end;
    UBYTE buf[2048];
};

static LONG body_byte(struct Body *b)
{
    if (b->pos >= b->len)
    {
        if (b->end)
            return -1;
        b->len = ReadChunkBytes(b->iff, b->buf, sizeof(b->buf));
        b->pos = 0;
        if (b->len <= 0)
        {
            b->len = 0;
            b->end = TRUE;
            return -1;
        }
    }
    return b->buf[b->pos++];
}

/* one row of one plane; dst may be NULL (the mask).  FALSE at the end of the
 * data: what is missing stays clear */
static BOOL body_row(struct Body *b, UBYTE *dst, LONG bytes, BOOL packed)
{
    LONG n = 0, c, v;

    if (!packed)
    {
        for (; n < bytes; n++)
        {
            if ((v = body_byte(b)) < 0)
                return FALSE;
            if (dst) dst[n] = v;
        }
        return TRUE;
    }
    while (n < bytes)
    {
        if ((c = body_byte(b)) < 0)
            return FALSE;
        if (c < 128)
            for (c++; c > 0; c--)
            {
                if ((v = body_byte(b)) < 0)
                    return FALSE;
                if (n < bytes) { if (dst) dst[n] = v; n++; }
            }
        else if (c > 128)
        {
            if ((v = body_byte(b)) < 0)
                return FALSE;
            for (c = 257 - c; c > 0; c--)
                if (n < bytes) { if (dst) dst[n] = v; n++; }
        }
    }
    return TRUE;
}

/* to the BODY chunk, from the start of the file or clip */
static BOOL find_body(struct Ilbm *d, Object *o)
{
    ULONG source = 0;
    struct TagItem t[2];

    t[0].ti_Tag = DTA_SourceType; t[0].ti_Data = (ULONG)&source; t[1].ti_Tag = TAG_DONE;
    GetDTAttrsA(o, t);
    CloseIFF(d->iff);
    if (source == DTST_FILE)
        Seek((BPTR)d->iff->iff_Stream, 0, OFFSET_BEGINNING);
    if (OpenIFF(d->iff, IFFF_READ))
        return FALSE;
    return !StopChunk(d->iff, ID_ILBM, ID_BODY) && !ParseIFF(d->iff, IFFPARSE_SCAN);
}

static struct BitMap *decode(struct Ilbm *d, Object *o)
{
    LONG w = d->bmh.bmh_Width, h = d->bmh.bmh_Height, depth = d->bmh.bmh_Depth, y, p, bytes = ((w + 15) >> 4) * 2;
    LONG planes = depth + (d->bmh.bmh_Masking == mskHasMask);
    struct BitMap *bm;
    struct Body *b;
    BOOL more = TRUE;

    if (!find_body(d, o))
    {
        SetIoErr(DTERROR_NOT_ENOUGH_DATA);
        return NULL;
    }
    if (!(b = AllocMem(sizeof(*b), MEMF_PUBLIC)) || !(bm = AllocBitMap(w, h, depth, BMF_CLEAR, NULL)))
    {
        if (b)
            FreeMem(b, sizeof(*b));
        SetIoErr(ERROR_NO_FREE_STORE);
        return NULL;
    }
    b->iff = d->iff;
    b->pos = b->len = 0;
    b->end = FALSE;
    for (y = 0; y < h && more; y++)
        for (p = 0; p < planes && more; p++)
            more = body_row(b, p < depth ? (UBYTE *)bm->Planes[p] + y * bm->BytesPerRow : NULL, bytes, d->bmh.bmh_Compression == cmpByteRun1);
    FreeMem(b, sizeof(*b));
    return bm;
}

static BOOL read_header(struct Ilbm *d, Object *o)
{
    static LONG props[] = { ID_ILBM, ID_BMHD, ID_ILBM, ID_CMAP, ID_ILBM, ID_CAMG, ID_ILBM, ID_GRAB, ID_ILBM, ID_NAME };
    struct StoredProperty *sp;
    struct BitMapHeader *bmh = NULL;
    struct ColorRegister *regs = NULL;
    ULONG *cregs = NULL, mode = 0;
    Point *grab = NULL;
    STRPTR name = NULL;
    struct TagItem t[7];
    LONG n, i, colors;

    if (PropChunks(d->iff, props, 5) || StopChunk(d->iff, ID_ILBM, ID_BODY) || ParseIFF(d->iff, IFFPARSE_SCAN))
    {
        SetIoErr(ERROR_SEEK_ERROR);             /* no body (probe datatypes/picture) */
        return FALSE;
    }
    if (!(sp = FindProp(d->iff, ID_ILBM, ID_BMHD)) || sp->sp_Size < (LONG)sizeof(d->bmh))
    {
        SetIoErr(ERROR_REQUIRED_ARG_MISSING);
        return FALSE;
    }
    CopyMem(sp->sp_Data, &d->bmh, sizeof(d->bmh));
    if (d->bmh.bmh_Compression > cmpByteRun1)
    {
        SetIoErr(DTERROR_COULDNT_OPEN);
        return FALSE;
    }
    if (!d->bmh.bmh_Width || !d->bmh.bmh_Height || !d->bmh.bmh_Depth || d->bmh.bmh_Depth > 8)
    {
        SetIoErr(DTERROR_INVALID_DATA);
        return FALSE;
    }
    if ((sp = FindProp(d->iff, ID_ILBM, ID_CAMG)) && sp->sp_Size >= 4)
        mode = *(ULONG *)sp->sp_Data;

    colors = 1 << d->bmh.bmh_Depth;
    sp = FindProp(d->iff, ID_ILBM, ID_CMAP);
    n = sp ? sp->sp_Size / 3 : 0;
    if (n > 256) n = 256;
    if (n > colors) colors = n;

    t[0].ti_Tag = PDTA_NumColors;   t[0].ti_Data = colors;
    t[1].ti_Tag = PDTA_ModeID;      t[1].ti_Data = mode;
    t[2].ti_Tag = DTA_NominalHoriz; t[2].ti_Data = d->bmh.bmh_Width;
    t[3].ti_Tag = DTA_NominalVert;  t[3].ti_Data = d->bmh.bmh_Height;
    t[4].ti_Tag = TAG_IGNORE;
    t[5].ti_Tag = TAG_DONE;
    {
        struct StoredProperty *nm = FindProp(d->iff, ID_ILBM, ID_NAME);
        if (nm && nm->sp_Size > 0 && (name = AllocMem(nm->sp_Size + 1, MEMF_PUBLIC | MEMF_CLEAR)))
        {
            CopyMem(nm->sp_Data, name, nm->sp_Size);
            t[4].ti_Tag = DTA_ObjName; t[4].ti_Data = (ULONG)name;
        }
        SetDTAttrsA(o, NULL, NULL, t);
        if (name)
            FreeMem(name, nm->sp_Size + 1);
    }

    t[0].ti_Tag = PDTA_BitMapHeader;   t[0].ti_Data = (ULONG)&bmh;
    t[1].ti_Tag = PDTA_ColorRegisters; t[1].ti_Data = (ULONG)&regs;
    t[2].ti_Tag = PDTA_CRegs;          t[2].ti_Data = (ULONG)&cregs;
    t[3].ti_Tag = PDTA_Grab;           t[3].ti_Data = (ULONG)&grab;
    t[4].ti_Tag = TAG_DONE;
    GetDTAttrsA(o, t);
    if (!bmh || !regs || !cregs)
    {
        SetIoErr(ERROR_NO_FREE_STORE);
        return FALSE;
    }
    *bmh = d->bmh;
    for (i = 0; i < n; i++)
    {
        const UBYTE *c = (UBYTE *)sp->sp_Data + 3 * i;
        LONG j;
        regs[i].red = c[0]; regs[i].green = c[1]; regs[i].blue = c[2];
        for (j = 0; j < 3; j++)
            cregs[3 * i + j] = (ULONG)c[j] << 24 | (ULONG)c[j] << 16 | (ULONG)c[j] << 8 | c[j];
    }
    if (grab && (sp = FindProp(d->iff, ID_ILBM, ID_GRAB)) && sp->sp_Size >= 4)
        *grab = *(Point *)sp->sp_Data;
    return TRUE;
}

ULONG classlib_Dispatcher(register Class *cl __asm("a0"), register Object *o __asm("a2"),
                          register Msg msg __asm("a1"))
{
    switch (msg->MethodID)
    {
        case OM_NEW:
        {
            struct Ilbm *d;
            struct DataType *dt = NULL;
            struct TagItem t[3];

            if (!(o = (Object *)CL_DoSuperMethodA(cl, o, msg)))
                return 0;
            d = INST_DATA(cl, o);
            d->iff = NULL;
            t[0].ti_Tag = DTA_Handle;   t[0].ti_Data = (ULONG)&d->iff;
            t[1].ti_Tag = DTA_DataType; t[1].ti_Data = (ULONG)&dt;
            t[2].ti_Tag = TAG_DONE;
            GetDTAttrsA(o, t);
            if (!dt || (dt->dtn_Header->dth_Flags & DTF_TYPE_MASK) != DTF_IFF)
                d->iff = NULL;                          /* not an IFFHandle */
            if (!d->iff || !read_header(d, o))
            {
                ULONG m = OM_DISPOSE;
                LONG err = d->iff ? IoErr() : ERROR_OBJECT_WRONG_TYPE;
                CL_CoerceMethodA(cl, o, (Msg)&m);
                SetIoErr(err);
                return 0;
            }
            return (ULONG)o;
        }

        case LXA_PDTM_DECODE:
            return (((struct lxaDecode *)msg)->bm = decode(INST_DATA(cl, o), o)) != NULL;

        case DTM_WRITE:
        {
            /* the local format of an ILBM is IFF */
            struct dtWrite w = *(struct dtWrite *)msg;
            w.dtw_Mode = DTWM_IFF;
            return CL_DoSuperMethodA(cl, o, (Msg)&w);
        }
    }
    return CL_DoSuperMethodA(cl, o, msg);
}
