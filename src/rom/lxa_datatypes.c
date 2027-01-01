/*
 * lxa datatypes.library
 *
 * The library finds out which data type a file has (built-in descriptors
 * and those in DEVS:DataTypes), opens the class that handles it
 * (LIBS:datatypes/<name>.datatype) and creates a BOOPSI object of it.  All
 * classes descend from "datatypesclass", a subclass of gadgetclass, which
 * lives here: names, source, scroll positions, layout in a process of its
 * own.  Behaviour follows AmigaOS 3.1 (probes datatypes/types, picture,
 * window).  Classes: src/rom/datatypes/.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <exec/initializers.h>
#include <intuition/intuition.h>
#include <intuition/classes.h>
#include <intuition/classusr.h>
#include <intuition/gadgetclass.h>
#include <intuition/cghooks.h>
#include <intuition/icclass.h>
#include <dos/dostags.h>
#include <libraries/iffparse.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/utility_protos.h>
#include <clib/iffparse_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/intuition.h>
#include <inline/utility.h>
#include <inline/iffparse.h>

#include "datatypes/dtpriv.h"
#include "util.h"

#define VERSION    40
#define REVISION   6
#define EXLIBNAME  "datatypes"
#define EXLIBVER   " 40.6 (25.8.93)\r\n"

char __aligned _g_datatypes_ExLibName [] = EXLIBNAME ".library";
char __aligned _g_datatypes_ExLibID   [] = "DataTypes" EXLIBVER;   /* as on AmigaOS 3.1 */
char __aligned _g_datatypes_Copyright [] = "(C)opyright 2026 by G. Bartsch. Licensed under the MIT License.";

char __aligned _g_datatypes_VERSTRING [] = "\0$VER: " EXLIBNAME EXLIBVER;

struct ExecBase *SysBase = NULL;
struct DosLibrary *DOSBase = NULL;
struct Library *IntuitionBase = NULL;
struct Library *UtilityBase = NULL;
struct Library *IFFParseBase = NULL;    /* opened with the first IFF object */

/*---------------------------------------------------------------------------
 * Error strings (DTERROR_* constants from datatypes.h)
 *---------------------------------------------------------------------------*/

/* AmigaOS 3.1 texts (reference-verified, Phase 220): no text for 2009, which is V44. */
static const char * const _dt_error_strings[] =
{
    /* 2000 */ "Unknown data type for %s",
    /* 2001 */ "Couldn't save %s",
    /* 2002 */ "Couldn't open %s",
    /* 2003 */ "Couldn't send message",
    /* 2004 */ "Couldn't open clipboard",
    /* 2005 */ "Unknown data type",
    /* 2006 */ "Unknown compression type",
    /* 2007 */ "Not enough data",
    /* 2008 */ "Invalid data",
};

#define DT_ERROR_BASE   2000
#define DT_ERROR_MAX    2008

/* ---- small helpers ------------------------------------------------------- */

static LONG dt_len(const char *s)
{
    LONG n = 0;
    if (s)
        while (s[n])
            n++;
    return n;
}

static STRPTR dt_strdup(const char *s)
{
    LONG n = dt_len(s);
    STRPTR c;

    if (!s || !(c = AllocVec(n + 1, MEMF_PUBLIC)))
        return NULL;
    CopyMem((APTR)s, c, n + 1);
    return c;
}

static UBYTE dt_lower(UBYTE c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

static void dt_zero(APTR p, LONG n)
{
    UBYTE *b = p;
    while (n-- > 0)
        *b++ = 0;
}

typedef ULONG (*dt_dispatcher_fn)(register Class *cl __asm("a0"), register Object *o __asm("a2"), register Msg msg __asm("a1"));

static ULONG dt_coerce(Class *cl, Object *o, APTR msg)
{
    return ((dt_dispatcher_fn)cl->cl_Dispatcher.h_Entry)(cl, o, (Msg)msg);
}

#define DT_SUPER(cl, o, msg)  dt_coerce((cl)->cl_Super, o, msg)
#define DT_DO(o, msg)         dt_coerce(OCLASS(o), o, msg)

/* ---- descriptors ---------------------------------------------------------
 *
 * The IFF types and AmigaGuide as AmigaOS 3.1's Workbench installs them in
 * DEVS:DataTypes (probes datatypes/types, suite datatypes/test_basic); files
 * in DEVS:DataTypes add to these or replace those of the same name.
 */

struct DTEntry
{
    struct DTEntry       *next;
    struct DataTypeHeader hdr;
};

#define DT_ANY  (-1)
static WORD mask_ilbm[12] = { 'F','O','R','M', DT_ANY,DT_ANY,DT_ANY,DT_ANY, 'I','L','B','M' };
static WORD mask_8svx[12] = { 'F','O','R','M', DT_ANY,DT_ANY,DT_ANY,DT_ANY, '8','S','V','X' };
static WORD mask_ftxt[12] = { 'F','O','R','M', DT_ANY,DT_ANY,DT_ANY,DT_ANY, 'F','T','X','T' };
static WORD mask_anim[12] = { 'F','O','R','M', DT_ANY,DT_ANY,DT_ANY,DT_ANY, 'A','N','I','M' };
static WORD mask_guide[9] = { '@','d','a','t','a','b','a','s','e' };
static WORD mask_cdxl[3]  = { 1, DT_ANY, 0 };

#define DT_TYPE(name, base, mask, len, group, id, flags) \
    { (STRPTR)name, (STRPTR)base, (STRPTR)"#?", mask, group, id, len, 0, flags, 0 }

static struct DTEntry dt_builtin[] =
{
    { &dt_builtin[1], DT_TYPE("ILBM", "ilbm", mask_ilbm, 12, GID_PICTURE, MAKE_ID('i','l','b','m'), DTF_IFF) },
    { &dt_builtin[2], DT_TYPE("8SVX", "8svx", mask_8svx, 12, GID_SOUND, MAKE_ID('8','s','v','x'), DTF_IFF) },
    { &dt_builtin[3], DT_TYPE("FTXT", "ascii", mask_ftxt, 12, GID_TEXT, MAKE_ID('f','t','x','t'), DTF_IFF) },
    { &dt_builtin[4], DT_TYPE("ANIM", "anim", mask_anim, 12, GID_ANIMATION, MAKE_ID('a','n','i','m'), DTF_IFF) },
    { &dt_builtin[5], DT_TYPE("AmigaGuide", "amigaguide", mask_guide, 9, GID_DOCUMENT, MAKE_ID('a','m','i','g'), DTF_ASCII) },
    { NULL,           DT_TYPE("CDXL", "cdxl", mask_cdxl, 3, GID_MOVIE, MAKE_ID('c','d','x','l'), DTF_BINARY) },
};

/* what a file is when no descriptor fits */
static struct DataTypeHeader dt_hdr_binary =
    { (STRPTR)"binary", (STRPTR)"binary", NULL, NULL, GID_SYSTEM, MAKE_ID('b','i','n','a'), 0, 0, DTF_BINARY, 0 };
static struct DataTypeHeader dt_hdr_ascii =
    { (STRPTR)"ascii", (STRPTR)"ascii", NULL, NULL, GID_TEXT, MAKE_ID('a','s','c','i'), 0, 0, DTF_ASCII, 0 };
static struct DataTypeHeader dt_hdr_iff =
    { (STRPTR)"iff", (STRPTR)"iff", NULL, NULL, GID_SYSTEM, MAKE_ID('i','f','f',0), 0, 0, DTF_IFF, 0 };
static struct DataTypeHeader dt_hdr_directory =
    { (STRPTR)"directory", (STRPTR)"directory", NULL, NULL, GID_SYSTEM, MAKE_ID('d','i','r','e'), 0, 0, DTF_MISC, 0 };

static struct DTEntry *dt_list = &dt_builtin[0];
static BOOL            dt_scanned;
static struct SignalSemaphore dt_sem;

/* a DTYP file: FORM DTYP with a DTHD chunk, whose strings and mask are
 * offsets into the chunk */
static void dt_read_descriptor(const char *path)
{
    BPTR fh = Open((STRPTR)path, MODE_OLDFILE);
    UBYTE *buf, *p, *end, *dthd = NULL;
    LONG size;
    BOOL code = FALSE;

    if (!fh)
        return;
    Seek(fh, 0, OFFSET_END);
    size = Seek(fh, 0, OFFSET_BEGINNING);
    if (size < 52 || size > 65536 || !(buf = AllocVec(size + 1, MEMF_PUBLIC | MEMF_CLEAR)))
    {
        Close(fh);
        return;
    }
    size = Read(fh, buf, size);
    Close(fh);
    end = buf + size;
    if (size >= 12 && *(ULONG *)buf == ID_FORM && *(ULONG *)(buf + 8) == ID_DTYP)
        for (p = buf + 12; p + 8 <= end; )
        {
            ULONG len = *(ULONG *)(p + 4);
            if (len > (ULONG)(end - p - 8))
                break;
            if (*(ULONG *)p == ID_DTHD && len >= DTHSIZE)
                dthd = p + 8;
            else if (*(ULONG *)p == ID_CODE)
                code = TRUE;
            p += 8 + ((len + 1) & ~1UL);
        }
    if (code)
    {
        /* its comparison routine decides, and lxa cannot run it yet */
        LXA_UNIMPLEMENTED("datatypes", "ObtainDataTypeA", "partial: descriptors with a comparison routine (DTCD) are skipped (Phase 253)");
        dthd = NULL;
    }
    if (dthd)
    {
        struct DTEntry *e = AllocMem(sizeof(*e), MEMF_PUBLIC | MEMF_CLEAR), **l;
        struct DataTypeHeader *h;
        ULONG max = end - dthd;

        if (e)
        {
            h = &e->hdr;
            CopyMem(dthd, h, DTHSIZE);
            if ((ULONG)h->dth_Name < max && (ULONG)h->dth_BaseName < max && (ULONG)h->dth_Pattern < max &&
                (ULONG)h->dth_Mask < max && h->dth_MaskLen >= 0 && (ULONG)h->dth_Mask + 2 * h->dth_MaskLen <= max)
            {
                h->dth_Name     = (STRPTR)(dthd + (ULONG)h->dth_Name);
                h->dth_BaseName = (STRPTR)(dthd + (ULONG)h->dth_BaseName);
                h->dth_Pattern  = (STRPTR)(dthd + (ULONG)h->dth_Pattern);
                h->dth_Mask     = (WORD *)(dthd + (ULONG)h->dth_Mask);
                for (l = &dt_list; *l; l = &(*l)->next)
                    if (!Stricmp((*l)->hdr.dth_Name, h->dth_Name))
                    {
                        *l = (*l)->next;
                        break;
                    }
                for (l = &dt_list; *l && (WORD)(*l)->hdr.dth_Priority > (WORD)h->dth_Priority; l = &(*l)->next) ;
                e->next = *l;
                *l = e;
                return;                         /* buf stays: the strings are in it */
            }
            FreeMem(e, sizeof(*e));
        }
    }
    FreeVec(buf);
}

static void dt_scan(void)
{
    struct FileInfoBlock *fib;
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR oldwin = me->pr_WindowPtr;
    char path[160];
    BPTR lock;

    ObtainSemaphore(&dt_sem);
    if (!dt_scanned && me->pr_Task.tc_Node.ln_Type == NT_PROCESS)
    {
        dt_scanned = TRUE;
        me->pr_WindowPtr = (APTR)-1;
        if ((fib = AllocDosObject(DOS_FIB, NULL)))
        {
            if ((lock = Lock((STRPTR)"DEVS:DataTypes", ACCESS_READ)))
            {
                if (Examine(lock, fib))
                    while (ExNext(lock, fib))
                    {
                        LONG n = dt_len((char *)fib->fib_FileName);
                        if (fib->fib_DirEntryType >= 0 || (n > 5 && !Stricmp(fib->fib_FileName + n - 5, (STRPTR)".info")))
                            continue;
                        CopyMem("DEVS:DataTypes/", path, 15);
                        CopyMem(fib->fib_FileName, path + 15, n + 1);
                        dt_read_descriptor(path);
                    }
                UnLock(lock);
            }
            FreeDosObject(DOS_FIB, fib);
        }
        me->pr_WindowPtr = oldwin;
    }
    ReleaseSemaphore(&dt_sem);
}

/* IFF, text or binary, from the first bytes of a file */
static UWORD dt_kind(const UBYTE *b, LONG n)
{
    LONG i, high = 0;

    if (n >= 4)
    {
        ULONG id = (ULONG)b[0] << 24 | (ULONG)b[1] << 16 | b[2] << 8 | b[3];
        if (id == ID_FORM || id == ID_LIST || id == ID_CAT)
            return DTF_IFF;
    }
    /* control codes that do not belong into a text, or a quarter of the
     * bytes beyond ASCII (probe datatypes/bytes) */
    for (i = 0; i < n; i++)
    {
        if ((b[i] < 32 && !(b[i] >= 7 && b[i] <= 13) && b[i] != 17 && b[i] != 19 && b[i] != 27) ||
            (b[i] >= 128 && b[i] < 160 && b[i] != 0x9b))
            return DTF_BINARY;
        if (b[i] >= 128)
            high++;
    }
    return high && high * 4 >= n ? DTF_BINARY : DTF_ASCII;
}

static BOOL dt_matches(struct DataTypeHeader *h, const UBYTE *b, LONG n, UWORD kind, const char *name)
{
    UWORD type = h->dth_Flags & DTF_TYPE_MASK;
    BOOL cased = (h->dth_Flags & DTF_CASE) != 0;
    LONG i;

    if (type != kind && type != DTF_BINARY)
        return FALSE;
    if (h->dth_MaskLen > n)
        return FALSE;
    for (i = 0; i < h->dth_MaskLen; i++)
    {
        WORD m = h->dth_Mask[i];
        if (m < 0)
            continue;
        if (cased || kind != DTF_ASCII ? (UBYTE)m != b[i] : dt_lower(m) != dt_lower(b[i]))
            return FALSE;
    }
    if (h->dth_Pattern && h->dth_Pattern[0] && !(h->dth_Pattern[0] == '#' && h->dth_Pattern[1] == '?' && !h->dth_Pattern[2]))
    {
        LONG len = 2 * dt_len((char *)h->dth_Pattern) + 4;
        UBYTE *tok = AllocVec(len, MEMF_PUBLIC);
        BOOL ok = FALSE;
        if (tok)
        {
            ok = ParsePatternNoCase(h->dth_Pattern, tok, len) >= 0 && MatchPatternNoCase(tok, (STRPTR)name);
            FreeVec(tok);
        }
        return ok;
    }
    return h->dth_MaskLen > 0 || (h->dth_Pattern && h->dth_Pattern[0]);
}

static struct DataTypeHeader *dt_identify(const UBYTE *b, LONG n, const char *name)
{
    UWORD kind = dt_kind(b, n);
    struct DTEntry *e;

    dt_scan();
    for (e = dt_list; e; e = e->next)
        if (dt_matches(&e->hdr, b, n, kind, name))
            return &e->hdr;
    return kind == DTF_IFF ? &dt_hdr_iff : kind == DTF_ASCII ? &dt_hdr_ascii : &dt_hdr_binary;
}

/* the type of a locked file; NULL for an empty one */
static struct DataTypeHeader *dt_header_for_lock(BPTR lock)
{
    struct FileInfoBlock *fib;
    struct DataTypeHeader *hdr = NULL;
    UBYTE buf[64];
    BPTR fh, dup;
    LONG n;

    if (!(fib = AllocDosObject(DOS_FIB, NULL)))
        return NULL;
    if (Examine(lock, fib))
    {
        if (fib->fib_DirEntryType > 0)
            hdr = &dt_hdr_directory;
        else if ((dup = DupLock(lock)))
        {
            if ((fh = OpenFromLock(dup)))
            {
                n = Read(fh, buf, sizeof(buf));
                Close(fh);
                if (n > 0)
                    hdr = dt_identify(buf, n, (char *)fib->fib_FileName);
            }
            else
                UnLock(dup);
        }
    }
    FreeDosObject(DOS_FIB, fib);
    return hdr;
}

static struct DataType *dt_make(struct DataTypeHeader *src)
{
    struct { struct DataType dt; struct DataTypeHeader hdr; } *d = AllocVec(sizeof(*d), MEMF_PUBLIC | MEMF_CLEAR);

    if (!d)
    {
        SetIoErr(ERROR_NO_FREE_STORE);
        return NULL;
    }
    d->hdr = *src;
    d->dt.dtn_Header = &d->hdr;
    d->dt.dtn_Length = sizeof(*d);
    d->dt.dtn_Node1.ln_Name = d->dt.dtn_Node2.ln_Name = (char *)d->hdr.dth_Name;
    NEWLIST(&d->dt.dtn_ToolList);
    return &d->dt;
}

/* the FORM type in the clipboard */
static struct DataTypeHeader *dt_header_for_clip(ULONG unit)
{
    struct IFFHandle *iff;
    struct DataTypeHeader *hdr = NULL;

    if (!IFFParseBase && !(IFFParseBase = OpenLibrary((STRPTR)"iffparse.library", 39)))
        return NULL;
    if ((iff = AllocIFF()))
    {
        if ((iff->iff_Stream = (ULONG)OpenClipboard(unit)))
        {
            InitIFFasClip(iff);
            if (!OpenIFF(iff, IFFF_READ))
            {
                struct ContextNode *cn;
                if (!ParseIFF(iff, IFFPARSE_STEP) && (cn = CurrentChunk(iff)))
                {
                    ULONG b[3];
                    b[0] = cn->cn_ID; b[1] = 0; b[2] = cn->cn_Type;
                    hdr = dt_identify((UBYTE *)b, 12, "");
                }
                CloseIFF(iff);
            }
            CloseClipboard((struct ClipboardHandle *)iff->iff_Stream);
        }
        FreeIFF(iff);
    }
    return hdr;
}

/* ---- datatypesclass ------------------------------------------------------ */

struct DTInst
{
    struct DTSpecialInfo si;
    struct FrameInfo     frame;
    struct IBox          domain;
    struct DataType     *dt;
    struct Library      *classbase;     /* set when the object owns dt and the open class library */
    STRPTR               name;
    ULONG                source;        /* DTST_* */
    APTR                 handle;        /* struct IFFHandle * or BPTR */
    BOOL                 is_iff;
    STRPTR               text[5];       /* DTA_ObjName ... DTA_ObjVersion */
    ULONG                objectid, userdata;
    LONG                 totalpvert, totalphoriz, nomvert, nomhoriz;
    struct Process      *proc;          /* the layout process */
    APTR                 layout;        /* what it works on */
};

static ULONG dt_methods[] = { OM_NEW, OM_DISPOSE, OM_SET, OM_GET, DTM_FRAMEBOX, ~0UL };
static Class *dt_class;

static BOOL dt_open_handle(struct DTInst *d)
{
    UWORD type = d->dt ? d->dt->dtn_Header->dth_Flags & DTF_TYPE_MASK : DTF_BINARY;

    if (d->source == DTST_FILE)
    {
        BPTR fh;
        if (type == DTF_MISC)
        {
            d->handle = (APTR)Lock(d->name, ACCESS_READ);
            if (!d->handle)
                SetIoErr(DTERROR_COULDNT_OPEN);
            return d->handle != NULL;
        }
        if (!(fh = Open(d->name, MODE_OLDFILE)))
        {
            SetIoErr(DTERROR_COULDNT_OPEN);
            return FALSE;
        }
        if (type != DTF_IFF)
        {
            d->handle = (APTR)fh;
            return TRUE;
        }
        if (IFFParseBase || (IFFParseBase = OpenLibrary((STRPTR)"iffparse.library", 39)))
        {
            struct IFFHandle *iff = AllocIFF();
            if (iff)
            {
                iff->iff_Stream = (ULONG)fh;
                InitIFFasDOS(iff);
                if (!OpenIFF(iff, IFFF_READ))
                {
                    d->handle = iff;
                    d->is_iff = TRUE;
                    return TRUE;
                }
                FreeIFF(iff);
            }
        }
        Close(fh);
        SetIoErr(ERROR_NO_FREE_STORE);
        return FALSE;
    }
    if (d->source == DTST_CLIPBOARD)
    {
        struct IFFHandle *iff;
        if (IFFParseBase && (iff = AllocIFF()))
        {
            if ((iff->iff_Stream = (ULONG)OpenClipboard((ULONG)d->name)))
            {
                InitIFFasClip(iff);
                if (!OpenIFF(iff, IFFF_READ))
                {
                    d->handle = iff;
                    d->is_iff = TRUE;
                    return TRUE;
                }
                CloseClipboard((struct ClipboardHandle *)iff->iff_Stream);
            }
            FreeIFF(iff);
        }
        SetIoErr(DTERROR_COULDNT_OPEN_CLIPBOARD);
        return FALSE;
    }
    return TRUE;
}

static void dt_close_handle(struct DTInst *d)
{
    if (!d->handle)
        return;
    if (d->is_iff)
    {
        struct IFFHandle *iff = d->handle;
        CloseIFF(iff);
        if (d->source == DTST_CLIPBOARD)
            CloseClipboard((struct ClipboardHandle *)iff->iff_Stream);
        else
            Close((BPTR)iff->iff_Stream);
        FreeIFF(iff);
    }
    else if (d->dt && (d->dt->dtn_Header->dth_Flags & DTF_TYPE_MASK) == DTF_MISC)
        UnLock((BPTR)d->handle);
    else
        Close((BPTR)d->handle);
    d->handle = NULL;
}

static LONG *dt_scroll_field(struct DTInst *d, ULONG tag)
{
    switch (tag)
    {
        case DTA_TopVert:       return &d->si.si_TopVert;
        case DTA_VisibleVert:   return &d->si.si_VisVert;
        case DTA_TotalVert:     return &d->si.si_TotVert;
        case DTA_VertUnit:      return &d->si.si_VertUnit;
        case DTA_TopHoriz:      return &d->si.si_TopHoriz;
        case DTA_VisibleHoriz:  return &d->si.si_VisHoriz;
        case DTA_TotalHoriz:    return &d->si.si_TotHoriz;
        case DTA_HorizUnit:     return &d->si.si_HorizUnit;
        case DTA_TotalPVert:    return &d->totalpvert;
        case DTA_TotalPHoriz:   return &d->totalphoriz;
        case DTA_NominalVert:   return &d->nomvert;
        case DTA_NominalHoriz:  return &d->nomhoriz;
        case DTA_ObjectID:      return (LONG *)&d->objectid;
        case DTA_UserData:      return (LONG *)&d->userdata;
    }
    return NULL;
}

static void dt_set(struct DTInst *d, struct TagItem *tags)
{
    struct TagItem *t, *state = tags;
    LONG *f, max;

    while ((t = NextTagItem(&state)))
    {
        if ((f = dt_scroll_field(d, t->ti_Tag)))
            *f = t->ti_Data;
        else if (t->ti_Tag >= DTA_ObjName && t->ti_Tag <= DTA_ObjVersion)
        {
            STRPTR *s = &d->text[t->ti_Tag - DTA_ObjName], n = dt_strdup((char *)t->ti_Data);
            if (*s)
                FreeVec(*s);
            *s = n;
        }
        else if (t->ti_Tag == LXA_DTA_ClassBase)
            d->classbase = (struct Library *)t->ti_Data;
    }
    /* the last page at most, the first at least (probe datatypes/window) */
    max = d->si.si_TotVert - d->si.si_VisVert;
    if (d->si.si_TopVert > max) d->si.si_TopVert = max;
    if (d->si.si_TopVert < 0)   d->si.si_TopVert = 0;
    max = d->si.si_TotHoriz - d->si.si_VisHoriz;
    if (d->si.si_TopHoriz > max) d->si.si_TopHoriz = max;
    if (d->si.si_TopHoriz < 0)   d->si.si_TopHoriz = 0;
}

static BOOL dt_get(struct DTInst *d, ULONG tag, ULONG *store)
{
    LONG *f = dt_scroll_field(d, tag);

    if (f)
    {
        *store = *f;
        return TRUE;
    }
    if (tag >= DTA_ObjName && tag <= DTA_ObjVersion)
    {
        *store = (ULONG)d->text[tag - DTA_ObjName];
        return TRUE;
    }
    switch (tag)
    {
        case DTA_Methods:       *store = (ULONG)dt_methods; return TRUE;
        case DTA_PrinterProc:   *store = 0; return TRUE;
        case DTA_LayoutProc:    *store = (ULONG)d->proc; return TRUE;
        case DTA_Name:          *store = d->source == DTST_CLIPBOARD ? (ULONG)d->name : d->name ? (ULONG)d->name : (ULONG)""; return TRUE;
        case DTA_SourceType:    *store = d->source; return TRUE;
        case DTA_Handle:        *store = (ULONG)d->handle; return TRUE;
        case DTA_DataType:      *store = (ULONG)d->dt; return TRUE;
        case DTA_Domain:        *store = (ULONG)&d->domain; return TRUE;
        case DTA_FrameInfo:     *store = (ULONG)&d->frame; return TRUE;
        case DTA_SelectDomain:  *store = 0; return TRUE;
    }
    return FALSE;
}

/* the gadget's box in its window, GFLG_REL* resolved, and how much of the
 * data it shows */
static void dt_set_domain(struct DTInst *d, struct Gadget *g, struct GadgetInfo *gi)
{
    struct IBox *b = &d->domain;

    b->Left = g->LeftEdge;
    b->Top = g->TopEdge;
    b->Width = g->Width;
    b->Height = g->Height;
    if (gi)
    {
        if (g->Flags & GFLG_RELRIGHT)  b->Left   += gi->gi_Domain.Width - 1;
        if (g->Flags & GFLG_RELBOTTOM) b->Top    += gi->gi_Domain.Height - 1;
        if (g->Flags & GFLG_RELWIDTH)  b->Width  += gi->gi_Domain.Width;
        if (g->Flags & GFLG_RELHEIGHT) b->Height += gi->gi_Domain.Height;
    }
    if (b->Width < 0)  b->Width = 0;
    if (b->Height < 0) b->Height = 0;
    d->si.si_VisVert  = b->Height / (d->si.si_VertUnit > 0 ? d->si.si_VertUnit : 1);
    d->si.si_VisHoriz = b->Width / (d->si.si_HorizUnit > 0 ? d->si.si_HorizUnit : 1);
}

static ULONG dt_dispatch(register Class *cl __asm("a0"), register Object *o __asm("a2"), register Msg msg __asm("a1"))
{
    struct DTInst *d;

    if (msg->MethodID == OM_NEW)
    {
        struct TagItem *tags = ((struct opSet *)msg)->ops_AttrList;
        ULONG source = GetTagData(DTA_SourceType, 0, tags), m = OM_DISPOSE, name;

        if (!source)
            return 0;           /* not for NewObject() (probe datatypes/types) */
        if (!(o = (Object *)DT_SUPER(cl, o, msg)))
            return 0;
        d = INST_DATA(cl, o);
        dt_zero(d, sizeof(*d));
        InitSemaphore(&d->si.si_Lock);
        d->si.si_VertUnit = d->si.si_HorizUnit = 1;
        ((struct Gadget *)o)->SpecialInfo = (APTR)&d->si;
        ((struct Gadget *)o)->Flags |= GFLG_RELSPECIAL;         /* wants GM_LAYOUT */
        d->source = source;
        d->dt = (struct DataType *)GetTagData(DTA_DataType, 0, tags);
        name = GetTagData(DTA_Name, 0, tags);
        d->name = source == DTST_CLIPBOARD ? (STRPTR)name : dt_strdup((char *)name);
        d->handle = (APTR)GetTagData(DTA_Handle, 0, tags);
        dt_set(d, tags);
        d->classbase = NULL;
        if (!dt_open_handle(d))
        {
            LONG err = IoErr();
            dt_coerce(cl, o, &m);
            SetIoErr(err);
            return 0;
        }
        return (ULONG)o;
    }

    d = INST_DATA(cl, o);
    switch (msg->MethodID)
    {
        case OM_DISPOSE:
        {
            LONG i;
            dt_close_handle(d);
            if (d->name && d->source != DTST_CLIPBOARD)
                FreeVec(d->name);
            for (i = 0; i < 5; i++)
                if (d->text[i])
                    FreeVec(d->text[i]);
            if (d->classbase && d->dt)
                FreeVec(d->dt);
            break;
        }

        case OM_SET:
        case OM_UPDATE:
            DT_SUPER(cl, o, msg);
            dt_set(d, ((struct opSet *)msg)->ops_AttrList);
            return 0;

        case OM_GET:
            if (dt_get(d, ((struct opGet *)msg)->opg_AttrID, ((struct opGet *)msg)->opg_Storage))
                return TRUE;
            /* what gadgetclass knows is not an attribute of the data type:
             * 3.1 reports nothing (probe datatypes/picture) */
            return 0;

        case GM_LAYOUT:
            dt_set_domain(d, (struct Gadget *)o, ((struct gpLayout *)msg)->gpl_GInfo);
            return TRUE;

        case DTM_PROCLAYOUT:
        case DTM_ASYNCLAYOUT:
            dt_set_domain(d, (struct Gadget *)o, ((struct gpLayout *)msg)->gpl_GInfo);
            return TRUE;

        case GM_RENDER:
        case GM_GOACTIVE:
        case GM_HANDLEINPUT:
        case GM_GOINACTIVE:
            return msg->MethodID == GM_GOACTIVE || msg->MethodID == GM_HANDLEINPUT ? GMR_NOREUSE : 0;

        case DTM_FRAMEBOX:
        {
            struct dtFrameBox *fb = (struct dtFrameBox *)msg;
            if (fb->dtf_FrameInfo)
                CopyMem(&d->frame, fb->dtf_FrameInfo, fb->dtf_SizeFrameInfo < sizeof(d->frame) ? fb->dtf_SizeFrameInfo : sizeof(d->frame));
            return TRUE;
        }
    }
    return DT_SUPER(cl, o, msg);
}

/* ---- library init / open / close ----------------------------------------- */

struct Library * __g_lxa_datatypes_InitLib ( register struct Library   *libbase __asm("d0"),
                                             register BPTR              seglist __asm("a0"),
                                             register struct ExecBase  *sysb __asm("a6"))
{
    SysBase = sysb;
    DOSBase = (struct DosLibrary *)OpenLibrary((CONST_STRPTR)"dos.library", 39);
    IntuitionBase = OpenLibrary((CONST_STRPTR)"intuition.library", 39);
    UtilityBase = OpenLibrary((CONST_STRPTR)"utility.library", 39);
    InitSemaphore(&dt_sem);
    if (!DOSBase || !IntuitionBase || !UtilityBase ||
        !(dt_class = MakeClass((ClassID)DATATYPESCLASS, (ClassID)"gadgetclass", NULL, sizeof(struct DTInst), 0)))
        return NULL;
    dt_class->cl_Dispatcher.h_Entry = (ULONG (*)())dt_dispatch;
    dt_class->cl_UserData = (ULONG)libbase;
    AddClass(dt_class);
    return libbase;
}

/* the public class stays in use by class libraries: never expunged */
BPTR __g_lxa_datatypes_ExpungeLib ( register struct Library *libbase __asm("a6") )
{
    return 0;
}

struct Library * __g_lxa_datatypes_OpenLib ( register struct Library *libbase __asm("a6") )
{
    libbase->lib_OpenCnt++;
    libbase->lib_Flags &= ~LIBF_DELEXP;
    return libbase;
}

BPTR __g_lxa_datatypes_CloseLib ( register struct Library *libbase __asm("a6") )
{
    libbase->lib_OpenCnt--;
    return 0;
}

ULONG __g_lxa_datatypes_ExtFuncLib ( void )
{
    return 0;
}

/* Reserved / private function stub */
ULONG _datatypes_Reserved ( void )
{
    return 0;
}

/* ---- the library functions ----------------------------------------------- */

/* -36 */
APTR _datatypes_ObtainDataTypeA ( register struct Library *DataTypesBase __asm("a6"),
                                  register ULONG type __asm("d0"),
                                  register APTR source __asm("a0"),
                                  register struct TagItem *tags __asm("a1") )
{
    struct DataTypeHeader *hdr;

    switch (type)
    {
        case DTST_FILE:
            if (!source)
            {
                SetIoErr(ERROR_REQUIRED_ARG_MISSING);
                return NULL;
            }
            if (!(hdr = dt_header_for_lock((BPTR)source)))
            {
                SetIoErr(0);                    /* an empty file (probe datatypes/types) */
                return NULL;
            }
            return dt_make(hdr);

        case DTST_CLIPBOARD:
            if (!(hdr = dt_header_for_clip((ULONG)source)))
            {
                SetIoErr(DTERROR_COULDNT_OPEN_CLIPBOARD);
                return NULL;
            }
            return dt_make(hdr);
    }
    /* DTST_RAM and others cannot be examined */
    SetIoErr(ERROR_NOT_IMPLEMENTED);
    return NULL;
}

/* -42 */
void _datatypes_ReleaseDataType ( register struct Library *DataTypesBase __asm("a6"),
                                  register APTR dt __asm("a0") )
{
    if (dt)
        FreeVec(dt);
}

/* the class of a DTST_RAM object of a group; an error code if there is none */
static const char *dt_group_class(ULONG group, LONG *err)
{
    *err = 0;
    switch (group)
    {
        case GID_TEXT:      return "ascii";
        case GID_SOUND:     return "sound";
        case GID_PICTURE:   return "picture";
        case GID_ANIMATION: return "animation";
        case GID_DOCUMENT:  *err = DTERROR_UNKNOWN_DATATYPE; return NULL;
        case 0:             return NULL;
    }
    *err = ERROR_BAD_NUMBER;
    return NULL;
}

/* -48 */
APTR _datatypes_NewDTObjectA ( register struct Library *DataTypesBase __asm("a6"),
                               register APTR name __asm("d0"),
                               register struct TagItem *tags __asm("a0") )
{
    ULONG source = GetTagData(DTA_SourceType, DTST_FILE, tags);
    ULONG group = GetTagData(DTA_GroupID, 0, tags);
    struct DataType *dt = NULL;
    const char *base = NULL;
    struct Library *cb;
    struct TagItem t[6];
    Object *o = NULL;
    char path[80];
    LONG err = 0, n;

    if (source == DTST_FILE)
    {
        BPTR lock;
        if (!name)
        {
            SetIoErr(0);
            return NULL;
        }
        if (!(lock = Lock((STRPTR)name, ACCESS_READ)))
        {
            SetIoErr(DTERROR_COULDNT_OPEN);
            return NULL;
        }
        dt = _datatypes_ObtainDataTypeA(DataTypesBase, DTST_FILE, (APTR)lock, NULL);
        err = IoErr();
        UnLock(lock);
        if (!dt)
        {
            SetIoErr(err);
            return NULL;
        }
    }
    else if (source == DTST_CLIPBOARD)
    {
        if (!(dt = _datatypes_ObtainDataTypeA(DataTypesBase, DTST_CLIPBOARD, name, NULL)))
            return NULL;
    }
    else if (!(base = dt_group_class(group, &err)))
    {
        SetIoErr(err);
        return NULL;
    }

    if (dt)
    {
        struct DataTypeHeader *h = dt->dtn_Header;
        /* a directory and the wrong group are no error, other system
         * files are (probe datatypes/types) */
        if ((group && h->dth_GroupID != group) || (h->dth_GroupID == GID_SYSTEM))
        {
            err = (group && h->dth_GroupID != group) || (h->dth_Flags & DTF_TYPE_MASK) == DTF_MISC ? 0 : DTERROR_UNKNOWN_DATATYPE;
            FreeVec(dt);
            SetIoErr(err);
            return NULL;
        }
        base = (char *)h->dth_BaseName;
    }

    CopyMem("datatypes/", path, 10);
    n = dt_len(base);
    if (n > 50)
        n = 50;
    CopyMem((APTR)base, path + 10, n);
    CopyMem(".datatype", path + 10 + n, 10);
    if ((cb = OpenLibrary((STRPTR)path, 0)))
    {
        Class *cl = dt_engine(cb);

        t[0].ti_Tag = DTA_Name;       t[0].ti_Data = (ULONG)name;
        t[1].ti_Tag = DTA_SourceType; t[1].ti_Data = source;
        t[2].ti_Tag = DTA_DataType;   t[2].ti_Data = (ULONG)dt;
        t[3].ti_Tag = tags ? TAG_MORE : TAG_DONE; t[3].ti_Data = (ULONG)tags;
        SetIoErr(0);
        if (cl)
            o = NewObjectA(cl, NULL, t);
        err = IoErr();
        if (o)
        {
            struct opSet s;
            t[0].ti_Tag = LXA_DTA_ClassBase; t[0].ti_Data = (ULONG)cb;
            t[1].ti_Tag = TAG_DONE;
            s.MethodID = OM_SET; s.ops_AttrList = t; s.ops_GInfo = NULL;
            DT_DO(o, &s);
        }
        else
            CloseLibrary(cb);
    }
    else
    {
        LXA_UNIMPLEMENTED("datatypes", "NewDTObjectA", "partial: only the classes in LIBS:datatypes exist - picture, ilbm, text and ascii (Phase 253)");
        err = DTERROR_UNKNOWN_DATATYPE;
    }
    if (!o)
    {
        if (dt)
            FreeVec(dt);
        SetIoErr(err);
    }
    return o;
}

/* the object's layout process has finished */
static void dt_wait_layout(Object *o)
{
    struct DTInst *d = INST_DATA(dt_class, o);
    while (d->si.si_Flags & DTSIF_LAYOUTPROC)
        Delay(1);
}

/* -54 */
void _datatypes_DisposeDTObject ( register struct Library *DataTypesBase __asm("a6"),
                                  register APTR object __asm("a0") )
{
    struct Library *cb;

    if (!object)
        return;
    dt_wait_layout(object);
    cb = ((struct DTInst *)INST_DATA(dt_class, object))->classbase;
    DisposeObject(object);
    if (cb)
        CloseLibrary(cb);
}

/* -60 */
ULONG _datatypes_SetDTAttrsA ( register struct Library *DataTypesBase __asm("a6"),
                               register APTR object __asm("a0"),
                               register APTR window __asm("a1"),
                               register APTR req __asm("a2"),
                               register struct TagItem *tags __asm("a3") )
{
    if (!object || !tags)
        return 0;
    if (!window)
    {
        struct opSet s;
        s.MethodID = OM_SET; s.ops_AttrList = tags; s.ops_GInfo = NULL;
        return DT_DO((Object *)object, &s);
    }
    return SetGadgetAttrsA((struct Gadget *)object, window, req, tags);
}

/* -66: the number of attributes the object has; the others read as 0 */
ULONG _datatypes_GetDTAttrsA ( register struct Library *DataTypesBase __asm("a6"),
                               register APTR object __asm("a0"),
                               register struct TagItem *tags __asm("a2") )
{
    struct TagItem *t, *state = tags;
    ULONG count = 0;

    if (!object)
        return 0;
    while ((t = NextTagItem(&state)))
    {
        struct opGet g;
        if (!t->ti_Data)
            continue;
        *(ULONG *)t->ti_Data = 0;
        g.MethodID = OM_GET; g.opg_AttrID = t->ti_Tag; g.opg_Storage = (ULONG *)t->ti_Data;
        if (DT_DO((Object *)object, &g))
            count++;
    }
    return count;
}

/* -72: intuition sends the gadget GM_LAYOUT, which starts the layout */
LONG _datatypes_AddDTObject ( register struct Library *DataTypesBase __asm("a6"),
                              register APTR window __asm("a0"),
                              register APTR requester __asm("a1"),
                              register APTR object __asm("a2"),
                              register LONG position __asm("d0") )
{
    if (!window || !object)
        return 0;
    ((struct Gadget *)object)->NextGadget = NULL;
    return (UWORD)AddGList(window, object, position, 1, requester);
}

/* -78 */
void _datatypes_RefreshDTObjectA ( register struct Library *DataTypesBase __asm("a6"),
                                   register APTR object __asm("a0"),
                                   register APTR window __asm("a1"),
                                   register APTR requester __asm("a2"),
                                   register struct TagItem *tags __asm("a3") )
{
    if (object && window)
        RefreshGList((struct Gadget *)object, window, requester, 1);
}

/* what the layout process gets from DoAsyncLayout() */
struct DTLayout
{
    Object           *o;
    struct gpLayout   gpl;
    struct GadgetInfo gi;
};

static void dt_layout_process(void)
{
    struct ExecBase *SysBase = *(struct ExecBase **)4;
    struct Process *me = (struct Process *)FindTask(NULL);
    struct DTLayout *l;
    struct DTInst *d;

    Forbid();                   /* the parent fills in tc_UserData first */
    l = me->pr_Task.tc_UserData;
    Permit();
    d = INST_DATA(dt_class, l->o);
    d->proc = me;
    d->layout = l;
    ObtainSemaphore(&d->si.si_Lock);
    /* again when a new size came meanwhile */
    do
    {
        d->si.si_Flags &= ~DTSIF_NEWSIZE;
        l->gpl.MethodID = DTM_ASYNCLAYOUT;
        DT_DO(l->o, &l->gpl);
    } while (d->si.si_Flags & DTSIF_NEWSIZE);
    ReleaseSemaphore(&d->si.si_Lock);
    if (l->gi.gi_DrInfo)
        FreeScreenDrawInfo(l->gi.gi_Screen, l->gi.gi_DrInfo);
    Forbid();                   /* until the process is gone: the object may go away */
    d->proc = NULL;
    d->layout = NULL;
    d->si.si_Flags &= ~(DTSIF_LAYOUT | DTSIF_LAYOUTPROC);
    FreeMem(l, sizeof(*l));
}

/* -84: sends the object DTM_ASYNCLAYOUT on a process of its own */
ULONG _datatypes_DoAsyncLayout ( register struct Library *DataTypesBase __asm("a6"),
                                 register APTR object __asm("a0"),
                                 register struct gpLayout *gpl __asm("a1") )
{
    struct DTInst *d;
    struct DTLayout *l;
    struct Process *p;
    struct TagItem t[9];
    BOOL busy;

    if (!object || !gpl)
        return 0;
    d = INST_DATA(dt_class, object);
    Forbid();
    busy = (d->si.si_Flags & DTSIF_LAYOUTPROC) != 0;
    d->si.si_Flags |= busy ? DTSIF_NEWSIZE : DTSIF_LAYOUT | DTSIF_LAYOUTPROC;
    if (busy && d->layout && gpl->gpl_GInfo)
        ((struct DTLayout *)d->layout)->gi.gi_Domain = gpl->gpl_GInfo->gi_Domain;
    Permit();
    if (busy)
        return 1;
    if ((l = AllocMem(sizeof(*l), MEMF_PUBLIC | MEMF_CLEAR)))
    {
        l->o = object;
        l->gpl = *gpl;
        if (gpl->gpl_GInfo)
        {
            l->gi = *gpl->gpl_GInfo;
            l->gi.gi_DrInfo = l->gi.gi_Screen ? GetScreenDrawInfo(l->gi.gi_Screen) : NULL;
            l->gpl.gpl_GInfo = &l->gi;
        }
        t[0].ti_Tag = NP_Entry;       t[0].ti_Data = (ULONG)dt_layout_process;
        t[1].ti_Tag = NP_Name;        t[1].ti_Data = (ULONG)"AsyncLayoutd";
        t[2].ti_Tag = NP_StackSize;   t[2].ti_Data = 16384;
        t[3].ti_Tag = NP_CopyVars;    t[3].ti_Data = FALSE;
        t[4].ti_Tag = NP_Input;       t[4].ti_Data = 0;
        t[5].ti_Tag = NP_Output;      t[5].ti_Data = 0;
        t[6].ti_Tag = NP_WindowPtr;   t[6].ti_Data = (ULONG)-1;
        t[7].ti_Tag = TAG_DONE;
        Forbid();
        if ((p = CreateNewProc(t)))
            p->pr_Task.tc_UserData = l;
        Permit();
        if (p)
            return 1;
        if (l->gi.gi_DrInfo)
            FreeScreenDrawInfo(l->gi.gi_Screen, l->gi.gi_DrInfo);
        FreeMem(l, sizeof(*l));
    }
    d->si.si_Flags &= ~(DTSIF_LAYOUT | DTSIF_LAYOUTPROC);
    return 0;
}

/* -90 */
ULONG _datatypes_DoDTMethodA ( register struct Library *DataTypesBase __asm("a6"),
                               register APTR object __asm("a0"),
                               register APTR window __asm("a1"),
                               register APTR requester __asm("a2"),
                               register APTR msg __asm("a3") )
{
    if (!object || !msg)
        return 0;
    if (!window)
        return DT_DO((Object *)object, msg);
    return DoGadgetMethodA((struct Gadget *)object, window, requester, msg);
}

/* -96: the object's former position, -1 if it was not there */
LONG _datatypes_RemoveDTObject ( register struct Library *DataTypesBase __asm("a6"),
                                 register APTR window __asm("a0"),
                                 register APTR object __asm("a1") )
{
    struct dtGeneral g;
    LONG pos;

    if (!window || !object)
        return -1;
    dt_wait_layout(object);
    pos = (WORD)RemoveGList(window, object, 1);
    g.MethodID = DTM_REMOVEDTOBJECT;
    g.dtg_GInfo = NULL;
    DT_DO((Object *)object, &g);
    return pos;
}

static ULONG dt_get1(Object *o, ULONG tag)
{
    struct opGet g;
    ULONG v = 0;
    g.MethodID = OM_GET; g.opg_AttrID = tag; g.opg_Storage = &v;
    return DT_DO(o, &g) ? v : 0;
}

/* -102 */
APTR _datatypes_GetDTMethods ( register struct Library *DataTypesBase __asm("a6"),
                               register APTR object __asm("a0") )
{
    return object ? (APTR)dt_get1(object, DTA_Methods) : NULL;
}

/* -108 */
APTR _datatypes_GetDTTriggerMethods ( register struct Library *DataTypesBase __asm("a6"),
                                      register APTR object __asm("a0") )
{
    return object ? (APTR)dt_get1(object, DTA_TriggerMethods) : NULL;
}

/* -114 */
ULONG _datatypes_PrintDTObjectA ( register struct Library *DataTypesBase __asm("a6"),
                                  register APTR object __asm("a0"),
                                  register APTR window __asm("a1"),
                                  register APTR requester __asm("a2"),
                                  register struct TagItem *tags __asm("a3") )
{
    LXA_UNIMPLEMENTED("datatypes", "PrintDTObjectA", "stub: no printing (Phase 253)");
    return 0;
}

/*---------------------------------------------------------------------------
 * -138: GetDTString
 *
 * Returns the localised string for a DTERROR_* constant.
 *---------------------------------------------------------------------------*/
STRPTR _datatypes_GetDTString ( register struct Library *DataTypesBase __asm("a6"),
                                register ULONG id __asm("d0") )
{
    DPRINTF (LOG_DEBUG, "_datatypes: GetDTString() id=%ld\n", id);

    if (id >= DT_ERROR_BASE && id <= (ULONG)DT_ERROR_MAX)
        return (STRPTR)_dt_error_strings[id - DT_ERROR_BASE];

    return NULL;
}


/*
 * Library structure definitions
 */

struct MyDataInit
{
    UWORD ln_Type_Init     ; UWORD ln_Type_Offset     ; UWORD ln_Type_Content     ;
    UBYTE ln_Name_Init     ; UBYTE ln_Name_Offset     ; ULONG ln_Name_Content     ;
    UWORD lib_Flags_Init   ; UWORD lib_Flags_Offset   ; UWORD lib_Flags_Content   ;
    UWORD lib_Version_Init ; UWORD lib_Version_Offset ; UWORD lib_Version_Content ;
    UWORD lib_Revision_Init; UWORD lib_Revision_Offset; UWORD lib_Revision_Content;
    UBYTE lib_IdString_Init; UBYTE lib_IdString_Offset; ULONG lib_IdString_Content;
    ULONG ENDMARK;
};

extern APTR              __g_lxa_datatypes_FuncTab [];
extern struct MyDataInit __g_lxa_datatypes_DataTab;
extern struct InitTable  __g_lxa_datatypes_InitTab;
extern APTR              __g_lxa_datatypes_EndResident;

static struct Resident __aligned ROMTag =
{
    RTC_MATCHWORD,                        // UWORD rt_MatchWord
    &ROMTag,                              // struct Resident *rt_MatchTag
    &__g_lxa_datatypes_EndResident,       // APTR  rt_EndSkip
    RTF_AUTOINIT,                         // UBYTE rt_Flags
    VERSION,                              // UBYTE rt_Version
    NT_LIBRARY,                           // UBYTE rt_Type
    0,                                    // BYTE  rt_Pri
    &_g_datatypes_ExLibName[0],           // char  *rt_Name
    &_g_datatypes_ExLibID[0],             // char  *rt_IdString
    &__g_lxa_datatypes_InitTab            // APTR  rt_Init
};

APTR __g_lxa_datatypes_EndResident;
struct Resident *__lxa_datatypes_ROMTag = &ROMTag;

struct InitTable __g_lxa_datatypes_InitTab =
{
    (ULONG)               sizeof(struct Library),
    (APTR              *) &__g_lxa_datatypes_FuncTab[0],
    (APTR)                &__g_lxa_datatypes_DataTab,
    (APTR)                __g_lxa_datatypes_InitLib
};

/*
 * Function table
 *
 * Standard library functions at -6 through -24
 * Then API functions starting at -30
 * Last entry at -138: GetDTString
 * Total: 4 standard + 19 API = 23 vectors
 */
APTR __g_lxa_datatypes_FuncTab [] =
{
    __g_lxa_datatypes_OpenLib,           // -6   Open
    __g_lxa_datatypes_CloseLib,          // -12  Close
    __g_lxa_datatypes_ExpungeLib,        // -18  Expunge
    __g_lxa_datatypes_ExtFuncLib,        // -24  Reserved
    /* API functions starting at -30 */
    _datatypes_Reserved,                 // -30  (private)
    _datatypes_ObtainDataTypeA,          // -36  ObtainDataTypeA
    _datatypes_ReleaseDataType,          // -42  ReleaseDataType
    _datatypes_NewDTObjectA,             // -48  NewDTObjectA
    _datatypes_DisposeDTObject,          // -54  DisposeDTObject
    _datatypes_SetDTAttrsA,              // -60  SetDTAttrsA
    _datatypes_GetDTAttrsA,              // -66  GetDTAttrsA
    _datatypes_AddDTObject,              // -72  AddDTObject
    _datatypes_RefreshDTObjectA,         // -78  RefreshDTObjectA
    _datatypes_DoAsyncLayout,            // -84  DoAsyncLayout
    _datatypes_DoDTMethodA,              // -90  DoDTMethodA
    _datatypes_RemoveDTObject,           // -96  RemoveDTObject
    _datatypes_GetDTMethods,             // -102 GetDTMethods
    _datatypes_GetDTTriggerMethods,      // -108 GetDTTriggerMethods
    _datatypes_PrintDTObjectA,           // -114 PrintDTObjectA
    _datatypes_Reserved,                 // -120 (private)
    _datatypes_Reserved,                 // -126 (private)
    _datatypes_Reserved,                 // -132 (private)
    _datatypes_GetDTString,              // -138 GetDTString
    (APTR) ((LONG)-1)
};

struct MyDataInit __g_lxa_datatypes_DataTab =
{
    /* ln_Type      */ INITBYTE(OFFSET(Node,         ln_Type),      NT_LIBRARY),
    /* ln_Name      */ 0x80, (UBYTE) (ULONG) OFFSET(Node,    ln_Name), (ULONG) &_g_datatypes_ExLibName[0],
    /* lib_Flags    */ INITBYTE(OFFSET(Library,      lib_Flags),    LIBF_SUMUSED|LIBF_CHANGED),
    /* lib_Version  */ INITWORD(OFFSET(Library,      lib_Version),  VERSION),
    /* lib_Revision */ INITWORD(OFFSET(Library,      lib_Revision), REVISION),
    /* lib_IdString */ 0x80, (UBYTE) (ULONG) OFFSET(Library, lib_IdString), (ULONG) &_g_datatypes_ExLibID[0],
    (ULONG) 0
};
