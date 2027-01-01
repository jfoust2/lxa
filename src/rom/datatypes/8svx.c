/*
 * lxa - 8svx.datatype: IFF 8SVX sounds for sound.datatype.
 *
 * Part of lxa. Licensed under the MIT License.
 *
 * Loads the whole body; of a stereo sound the left channel, as 3.1 does.
 * Behaviour: probe datatypes/sound.  Two files 3.1 cannot bear: one with a
 * rate of 0 (it divides by it; the default period stays) and one with a short
 * VHDR (refused).
 */
#include <libraries/iffparse.h>
#include <datatypes/soundclass.h>
#include <clib/iffparse_protos.h>
#include <clib/dos_protos.h>
#include <clib/datatypes_protos.h>
#include <inline/iffparse.h>
#include <inline/dos.h>
#include <inline/datatypes.h>

#include "../gadgets/classlib.h"
#include "dtpriv.h"

const char  classlib_LibName[]    = "8svx.datatype";
const char  classlib_LibID[]      = "8svx 40.1 (1.1.2027)\r\n";
const UWORD classlib_Version      = 40;
const UWORD classlib_Revision     = 1;
const char  classlib_SuperClass[] = SOUNDDTCLASS;
const UWORD classlib_InstSize     = 0;

struct DosLibrary     *DOSBase = NULL;
struct Library        *IFFParseBase = NULL;
struct Library        *DataTypesBase = NULL;
static struct Library *SoundBase;

static Class *svx_engine(register struct ClassLibBase *base __asm("a6"))
{
    return base->cb_Class;
}

APTR classlib_FuncTab[] =
{
    (APTR)classlib_Open,
    (APTR)classlib_Close,
    (APTR)classlib_Expunge,
    (APTR)classlib_ExtFunc,
    (APTR)svx_engine,
    (APTR)-1
};

BOOL classlib_Setup(void)
{
    DOSBase       = (struct DosLibrary *)OpenLibrary((STRPTR)"dos.library", 39);
    IFFParseBase  = OpenLibrary((STRPTR)"iffparse.library", 39);
    DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);
    SoundBase     = OpenLibrary((STRPTR)"datatypes/sound.datatype", 39);
    return DOSBase && IFFParseBase && DataTypesBase && SoundBase;
}

void classlib_Cleanup(void)
{
    if (SoundBase)     CloseLibrary(SoundBase);
    if (DataTypesBase) CloseLibrary(DataTypesBase);
    if (IFFParseBase)  CloseLibrary(IFFParseBase);
    if (DOSBase)       CloseLibrary((struct Library *)DOSBase);
    SoundBase = DataTypesBase = IFFParseBase = NULL;
    DOSBase = NULL;
}

/* chip memory, so that it is played from there */
static BYTE *sample_mem(ULONG n)
{
    BYTE *p = AllocVec(n, MEMF_CHIP);
    return p ? p : AllocVec(n, MEMF_PUBLIC);
}

/* Fibonacci delta: a pad byte, the first value, then two steps a byte */
static void unpack(const UBYTE *s, LONG n, BYTE *out)
{
    static const BYTE step[16] = { -34, -21, -13, -8, -5, -3, -2, -1, 0, 1, 2, 3, 5, 8, 13, 21 };
    BYTE v = s[1];
    LONG i;

    for (i = 2; i < n; i++)
    {
        *out++ = v += step[s[i] >> 4];
        *out++ = v += step[s[i] & 15];
    }
}

/* the error, or 0 */
static LONG load(Object *o, struct IFFHandle *iff)
{
    static LONG props[] = { ID_8SVX, ID_VHDR, ID_8SVX, ID_NAME, ID_8SVX, ID_CHAN };
    struct StoredProperty *sp;
    struct ContextNode *cn;
    struct VoiceHeader vh, *ovh;
    struct TagItem t[5];
    UBYTE *name = NULL;
    BYTE *s, *u;
    LONG n, namelen = 0;

    if (PropChunks(iff, props, 3) || StopChunk(iff, ID_8SVX, ID_BODY))
        return ERROR_NO_FREE_STORE;
    if (ParseIFF(iff, IFFPARSE_SCAN) || !(cn = CurrentChunk(iff)))
        return DTERROR_INVALID_DATA;
    if (!(sp = FindProp(iff, ID_8SVX, ID_VHDR)))
        return ERROR_REQUIRED_ARG_MISSING;
    if (sp->sp_Size < (LONG)sizeof(vh))
        return DTERROR_INVALID_DATA;
    CopyMem(sp->sp_Data, &vh, sizeof(vh));
    if (vh.vh_Compression > CMP_FIBDELTA)
        return DTERROR_UNKNOWN_COMPRESSION;

    n = cn->cn_Size;
    if (n <= 0 || !(s = sample_mem(n)))
        return ERROR_NO_FREE_STORE;
    if (ReadChunkBytes(iff, s, n) != n)
    {
        FreeVec(s);
        return DTERROR_INVALID_DATA;
    }
    if ((sp = FindProp(iff, ID_8SVX, ID_CHAN)) && sp->sp_Size >= 4 && *(ULONG *)sp->sp_Data == SAMPLETYPE_Stereo)
        n /= 2;
    if (vh.vh_Compression)
    {
        if (n < 3 || !(u = sample_mem(2 * (n - 2))))
        {
            FreeVec(s);
            return n < 3 ? DTERROR_NOT_ENOUGH_DATA : ERROR_NO_FREE_STORE;
        }
        unpack((UBYTE *)s, n, u);
        FreeVec(s);
        s = u;
        n = 2 * (n - 2);
    }

    if ((ovh = (struct VoiceHeader *)get1(o, SDTA_VoiceHeader)))
        *ovh = vh;
    tag(&t[0], SDTA_Sample, (ULONG)s);          /* the object frees it */
    tag(&t[1], SDTA_SampleLength, n);
    tag(&t[2], vh.vh_SamplesPerSec ? SDTA_Period : TAG_IGNORE,
        vh.vh_SamplesPerSec ? SysBase->ex_EClockFrequency * 5 / vh.vh_SamplesPerSec : 0);
    tag(&t[3], TAG_IGNORE, 0);
    tag(&t[4], TAG_DONE, 0);
    if ((sp = FindProp(iff, ID_8SVX, ID_NAME)) && sp->sp_Size > 0)
    {
        namelen = sp->sp_Size + 1;
        if ((name = AllocMem(namelen, MEMF_PUBLIC | MEMF_CLEAR)))
        {
            CopyMem(sp->sp_Data, name, sp->sp_Size);
            tag(&t[3], DTA_ObjName, (ULONG)name);
        }
    }
    else if (get1(o, DTA_SourceType) == DTST_FILE)
        tag(&t[3], DTA_ObjName, (ULONG)FilePart((STRPTR)get1(o, DTA_Name)));
    SetDTAttrsA(o, NULL, NULL, t);
    if (name)
        FreeMem(name, namelen);
    return 0;
}

ULONG classlib_Dispatcher(register Class *cl __asm("a0"), register Object *o __asm("a2"),
                          register Msg msg __asm("a1"))
{
    if (msg->MethodID == OM_NEW)
    {
        struct DataType *dt;
        struct IFFHandle *iff;
        LONG err = ERROR_OBJECT_WRONG_TYPE;

        if (!(o = (Object *)CL_DoSuperMethodA(cl, o, msg)))
            return 0;
        dt  = (struct DataType *)get1(o, DTA_DataType);
        iff = (struct IFFHandle *)get1(o, DTA_Handle);
        if (iff && dt && (dt->dtn_Header->dth_Flags & DTF_TYPE_MASK) == DTF_IFF)
            err = load(o, iff);
        if (err)
        {
            ULONG m = OM_DISPOSE;
            CL_CoerceMethodA(cl, o, (Msg)&m);
            SetIoErr(err);
            return 0;
        }
        return (ULONG)o;
    }
    return CL_DoSuperMethodA(cl, o, msg);
}
