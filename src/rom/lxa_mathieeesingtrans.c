/*
 * lxa_mathieeesingtrans.c - IEEE Single Precision Transcendental Math Library
 *
 * Disk library (LIBS:), as on AmigaOS 3.1.  The host calculates in double
 * precision and rounds once (EMU_CALL_IEEESP_ATAN ..), which gives the
 * results of 3.1's library on a machine with an FPU (probe math/singtrans).
 *
 * Registers: D0 = argument, result in D0; IEEESPPow: D1 = exponent,
 * D0 = base; IEEESPSincos: A0 = address for the cosine.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <exec/initializers.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>

#include "util.h"

#define VERSION    37
#define REVISION   1
#define EXLIBNAME  "mathieeesingtrans"
#define EXLIBVER   " 37.1 (21.1.91)"

char __aligned _g_mathieeesingtrans_ExLibName [] = EXLIBNAME ".library";
char __aligned _g_mathieeesingtrans_ExLibID   [] = EXLIBNAME EXLIBVER;
char __aligned _g_mathieeesingtrans_Copyright [] = "(C)opyright 2026 by G. Bartsch. Licensed under the MIT License.";

char __aligned _g_mathieeesingtrans_VERSTRING [] = "\0$VER: " EXLIBNAME EXLIBVER;

extern struct ExecBase *SysBase;

struct Library * __g_lxa_mathieeesingtrans_InitLib ( register struct Library   *libbase __asm("d0"),
                                           register BPTR              seglist __asm("a0"),
                                           register struct ExecBase  *sysb __asm("a6"))
{
    return libbase;
}

BPTR __g_lxa_mathieeesingtrans_ExpungeLib ( register struct Library *libbase __asm("a6") )
{
    return 0;
}

struct Library * __g_lxa_mathieeesingtrans_OpenLib ( register struct Library *libbase __asm("a6") )
{
    libbase->lib_OpenCnt++;
    libbase->lib_Flags &= ~LIBF_DELEXP;
    return libbase;
}

BPTR __g_lxa_mathieeesingtrans_CloseLib ( register struct Library *libbase __asm("a6") )
{
    libbase->lib_OpenCnt--;
    return 0;
}

ULONG __g_lxa_mathieeesingtrans_ExtFuncLib ( void )
{
    return 0;
}

/* D0 = first, D1 = second argument -> the host call's D1, D2; A0 as it is */
#define IEEESP_FUNC(name, func)                                 \
asm(                                                            \
"	.even\n"                                                    \
"_mathieeesingtrans_IEEESP" #name ":\n"                         \
"	move.l	d2,-(sp)\n"                                          \
"	move.l	d1,d2\n"                                             \
"	move.l	d0,d1\n"                                             \
"	move.l	#" #func ",d0\n"                                     \
"	.word	0x4afb\n"                                             \
"	move.l	(sp)+,d2\n"                                          \
"	rts\n");                                                    \
extern void mathieeesingtrans_IEEESP##name(void);

IEEESP_FUNC(Atan,   5140)
IEEESP_FUNC(Sin,    5141)
IEEESP_FUNC(Cos,    5142)
IEEESP_FUNC(Tan,    5143)
IEEESP_FUNC(Sincos, 5144)
IEEESP_FUNC(Sinh,   5145)
IEEESP_FUNC(Cosh,   5146)
IEEESP_FUNC(Tanh,   5147)
IEEESP_FUNC(Exp,    5148)
IEEESP_FUNC(Log,    5149)
IEEESP_FUNC(Pow,    5150)
IEEESP_FUNC(Sqrt,   5151)
IEEESP_FUNC(Tieee,  5152)
IEEESP_FUNC(Fieee,  5153)
IEEESP_FUNC(Asin,   5154)
IEEESP_FUNC(Acos,   5155)
IEEESP_FUNC(Log10,  5156)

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

extern APTR __g_lxa_mathieeesingtrans_FuncTab [];
extern struct MyDataInit __g_lxa_mathieeesingtrans_DataTab;
extern struct InitTable __g_lxa_mathieeesingtrans_InitTab;
extern APTR __g_lxa_mathieeesingtrans_EndResident;

static struct Resident __aligned ROMTag =
{
    RTC_MATCHWORD,
    &ROMTag,
    &__g_lxa_mathieeesingtrans_EndResident,
    RTF_AUTOINIT,
    VERSION,
    NT_LIBRARY,
    0,
    &_g_mathieeesingtrans_ExLibName[0],
    &_g_mathieeesingtrans_ExLibID[0],
    &__g_lxa_mathieeesingtrans_InitTab
};

APTR __g_lxa_mathieeesingtrans_EndResident;
struct Resident *__lxa_mathieeesingtrans_ROMTag = &ROMTag;

struct InitTable __g_lxa_mathieeesingtrans_InitTab =
{
    (ULONG)               sizeof(struct Library),
    (APTR              *) &__g_lxa_mathieeesingtrans_FuncTab[0],
    (APTR)                &__g_lxa_mathieeesingtrans_DataTab,
    (APTR)                __g_lxa_mathieeesingtrans_InitLib
};

APTR __g_lxa_mathieeesingtrans_FuncTab [] =
{
    __g_lxa_mathieeesingtrans_OpenLib,
    __g_lxa_mathieeesingtrans_CloseLib,
    __g_lxa_mathieeesingtrans_ExpungeLib,
    __g_lxa_mathieeesingtrans_ExtFuncLib,
    mathieeesingtrans_IEEESPAtan,       // offset = -30
    mathieeesingtrans_IEEESPSin,        // offset = -36
    mathieeesingtrans_IEEESPCos,        // offset = -42
    mathieeesingtrans_IEEESPTan,        // offset = -48
    mathieeesingtrans_IEEESPSincos,     // offset = -54
    mathieeesingtrans_IEEESPSinh,       // offset = -60
    mathieeesingtrans_IEEESPCosh,       // offset = -66
    mathieeesingtrans_IEEESPTanh,       // offset = -72
    mathieeesingtrans_IEEESPExp,        // offset = -78
    mathieeesingtrans_IEEESPLog,        // offset = -84
    mathieeesingtrans_IEEESPPow,        // offset = -90
    mathieeesingtrans_IEEESPSqrt,       // offset = -96
    mathieeesingtrans_IEEESPTieee,      // offset = -102
    mathieeesingtrans_IEEESPFieee,      // offset = -108
    mathieeesingtrans_IEEESPAsin,       // offset = -114
    mathieeesingtrans_IEEESPAcos,       // offset = -120
    mathieeesingtrans_IEEESPLog10,      // offset = -126
    (APTR) ((LONG)-1)
};

struct MyDataInit __g_lxa_mathieeesingtrans_DataTab =
{
    /* ln_Type      */ INITBYTE(OFFSET(Node,         ln_Type),      NT_LIBRARY),
    /* ln_Name      */ 0x80, (UBYTE) (ULONG) OFFSET(Node,    ln_Name), (ULONG) &_g_mathieeesingtrans_ExLibName[0],
    /* lib_Flags    */ INITBYTE(OFFSET(Library,      lib_Flags),    LIBF_SUMUSED|LIBF_CHANGED),
    /* lib_Version  */ INITWORD(OFFSET(Library,      lib_Version),  VERSION),
    /* lib_Revision */ INITWORD(OFFSET(Library,      lib_Revision), REVISION),
    /* lib_IdString */ 0x80, (UBYTE) (ULONG) OFFSET(Library, lib_IdString), (ULONG) &_g_mathieeesingtrans_ExLibID[0],
    (ULONG) 0
};
