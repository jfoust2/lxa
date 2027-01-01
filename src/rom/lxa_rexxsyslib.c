/*
 * lxa rexxsyslib.library (Phase 250)
 *
 * The ARexx systems library as on AmigaOS 3.1 (V36): the library base
 * with its static strings, character attribute table and the REXX public
 * port, argstrings, RexxMsg packets and the base lock.  The resident
 * process (SYS:System/RexxMast) activates rl_RexxPort and keeps the
 * Library List, the Clip List and the task count in this base; the
 * interpreter is SYS:System/ARexx (Regina with lxa's ARexx glue).
 *
 * Behaviour follows the reference (tests/probes/rexx/syslib.c, strings.c,
 * nodes.c, doscalls.c, vars.c).  Most vectors 3.1's fd file calls private
 * are documented in ARexx's rexx/rxslib.i and used by programs; the ones
 * that stay private here are the interface of 3.1's own RexxMast.
 *
 * Copyright (C) 2026 by G. Bartsch. Licensed under the MIT License.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <exec/initializers.h>
#include <exec/semaphores.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>

#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/dos_protos.h>
#include <inline/dos.h>

#include <rexx/rxslib.h>
#include <rexx/storage.h>
#include <rexx/rexxio.h>

#include "util.h"
#include "../include/lxa_rexxtask.h"

#define VERSION    36
#define REVISION   21
#define EXLIBNAME  "rexxsyslib"
#define EXLIBVER   " 36.21 (01.11.2026)"

char __aligned _g_rexxsyslib_ExLibName [] = EXLIBNAME ".library";
char __aligned _g_rexxsyslib_ExLibID   [] = EXLIBNAME EXLIBVER;
char __aligned _g_rexxsyslib_Copyright [] = "(C)opyright 2026 by G. Bartsch. Licensed under the MIT License.";

char __aligned _g_rexxsyslib_VERSTRING [] = "\0$VER: " EXLIBNAME EXLIBVER;

struct ExecBase   *SysBase = NULL;
struct DosLibrary *DOSBase = NULL;

/* the 3.1 base ends before rl_UtilityBase (lib_PosSize 252) */
#define RXS_POSSIZE ((ULONG)&((struct RxsLib *)0)->rl_UtilityBase)

/* LockRexxBase() serialises with this semaphore; rl_ReadLock counts */
static struct SignalSemaphore g_rexx_sem;

/*
 * The static strings of the base (struct NexxStr, a RexxArg without the
 * size).  Flags and hash as on 3.1: numbers are NSF_SOURCE|NSF_BINARY|
 * NSF_NUMBER|NSF_STRING (0x9a), words NSF_SOURCE|NSF_NOTNUM|NSF_STRING
 * (0x86); the hash is the byte sum.
 */
struct StaticNexx
{
    struct NexxStr ns;
};

#define NEXX(iv, len, flags, hash, s) { { (iv), (len), (flags), (hash), s } }

static struct StaticNexx g_nexx_null    = NEXX(0, 0, 0x86, 0x00, "");
static struct StaticNexx g_nexx_false   = NEXX(0, 1, 0x9a, 0x30, "0");
static struct StaticNexx g_nexx_true    = NEXX(1, 1, 0x9a, 0x31, "1");
static struct StaticNexx g_nexx_rexx    = NEXX(0, 4, 0x86, 0x47, "REXX");
static struct StaticNexx g_nexx_command  = NEXX(0, 7, 0x86, 0x05, "COMMAND");
static struct StaticNexx g_nexx_stdin   = NEXX(0, 5, 0x86, 0x7a, "STDIN");
static struct StaticNexx g_nexx_stdout  = NEXX(0, 6, 0x86, 0xd9, "STDOUT");
static struct StaticNexx g_nexx_stderr  = NEXX(0, 6, 0x86, 0xd5, "STDERR");

static char g_task_name[] = "ARexx";
static char g_rexx_dir[]  = "REXX:";

/*
 * The character attribute table (rl_CTABLE) of the reference: one byte
 * per character code.
 */
static const UBYTE g_ctable[256] =
{
    /* 0x00 */ 0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,
    /* 0x10 */ 0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,
    /* 0x20 */ 0x01,0x08,0x00,0x08,0x08,0x10,0x10,0x00,0x20,0x20,0x10,0x10,0x20,0x10,0x08,0x10,
    /* 0x30 */ 0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x0a,0x20,0x20,0x10,0x10,0x10,0x08,
    /* 0x40 */ 0x08,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,
    /* 0x50 */ 0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x4c,0x00,0x00,0x00,0x10,0x08,
    /* 0x60 */ 0x00,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,
    /* 0x70 */ 0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x8c,0x00,0x10,0x00,0x10,0x01,
    /* 0x80 */ 0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,
    /* 0x90 */ 0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,
    /* 0xa0 */ 0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    /* 0xb0 */ 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    /* 0xc0 */ 0x44,0x44,0x44,0x44,0x44,0x44,0x44,0x44,0x44,0x44,0x44,0x44,0x44,0x44,0x44,0x44,
    /* 0xd0 */ 0x44,0x44,0x44,0x44,0x44,0x44,0x44,0x00,0x44,0x44,0x44,0x44,0x44,0x44,0x44,0x44,
    /* 0xe0 */ 0x84,0x84,0x84,0x84,0x84,0x84,0x84,0x84,0x84,0x84,0x84,0x84,0x84,0x84,0x84,0x84,
    /* 0xf0 */ 0x84,0x84,0x84,0x84,0x84,0x84,0x84,0x00,0x84,0x84,0x84,0x84,0x84,0x84,0x84,0x84,
};

/*
 * Library init/open/close/expunge
 */

struct RxsLib * __g_lxa_rexxsyslib_InitLib ( register struct RxsLib    *rexxbase __asm("d0"),
                                             register BPTR              seglist __asm("a0"),
                                             register struct ExecBase  *sysb __asm("a6"))
{
    struct RxsLib *rl = rexxbase;

    SysBase = sysb;
    DOSBase = (struct DosLibrary *)OpenLibrary((CONST_STRPTR)"dos.library", 36);
    if (!DOSBase)
        return NULL;

    InitSemaphore(&g_rexx_sem);

    rl->rl_Flags      = 0;
    rl->rl_Shadow     = 0;
    rl->rl_SysBase    = sysb;
    rl->rl_DOSBase    = DOSBase;
    rl->rl_IeeeDPBase = NULL;
    rl->rl_SegList    = (LONG)seglist;
    rl->rl_NIL        = (LONG)Open((CONST_STRPTR)"NIL:", MODE_NEWFILE);
    rl->rl_Chunk      = RXSCHUNK;
    rl->rl_MaxNest    = RXSNEST;
    rl->rl_NULL       = &g_nexx_null.ns;
    rl->rl_FALSE      = &g_nexx_false.ns;
    rl->rl_TRUE       = &g_nexx_true.ns;
    rl->rl_REXX       = &g_nexx_rexx.ns;
    rl->rl_COMMAND    = &g_nexx_command.ns;
    rl->rl_STDIN      = &g_nexx_stdin.ns;
    rl->rl_STDOUT     = &g_nexx_stdout.ns;
    rl->rl_STDERR     = &g_nexx_stderr.ns;
    rl->rl_Version    = (STRPTR)&_g_rexxsyslib_ExLibID[0];
    rl->rl_TaskName   = (STRPTR)g_task_name;
    rl->rl_TaskPri    = RXSTPRI;
    rl->rl_TaskSeg    = 0;
    rl->rl_StackSize  = RXSSTACK;
    rl->rl_RexxDir    = (STRPTR)g_rexx_dir;
    rl->rl_CTABLE     = (STRPTR)g_ctable;
    rl->rl_Notice     = (STRPTR)&_g_rexxsyslib_Copyright[0];

    /* the REXX port stays inactive (no name, not public) until RexxMast
     * takes it over */
    rl->rl_RexxPort.mp_Node.ln_Type = 0;
    rl->rl_RexxPort.mp_Node.ln_Name = NULL;
    rl->rl_RexxPort.mp_Flags = PA_IGNORE;
    rl->rl_RexxPort.mp_SigBit = 0;
    rl->rl_RexxPort.mp_SigTask = NULL;
    NEWLIST(&rl->rl_RexxPort.mp_MsgList);

    rl->rl_ReadLock = 0;
    rl->rl_TraceFH  = 0;
    NEWLIST(&rl->rl_TaskList);
    rl->rl_NumTask  = 0;
    NEWLIST(&rl->rl_LibList);
    rl->rl_NumLib   = 0;
    NEWLIST(&rl->rl_ClipList);
    rl->rl_NumClip  = 0;
    NEWLIST(&rl->rl_MsgList);
    rl->rl_NumMsg   = 0;
    NEWLIST(&rl->rl_PgmList);
    rl->rl_NumPgm   = 0;
    rl->rl_TraceCnt = 0;
    rl->rl_avail    = 0;

    return rl;
}

BPTR __g_lxa_rexxsyslib_ExpungeLib ( register struct RxsLib *rexxbase __asm("a6") )
{
    /* the base carries the REXX port and the global lists: it stays */
    rexxbase->rl_Node.lib_Flags |= LIBF_DELEXP;
    return 0;
}

struct RxsLib * __g_lxa_rexxsyslib_OpenLib ( register struct RxsLib *rexxbase __asm("a6") )
{
    rexxbase->rl_Node.lib_OpenCnt++;
    rexxbase->rl_Node.lib_Flags &= ~LIBF_DELEXP;
    return rexxbase;
}

BPTR __g_lxa_rexxsyslib_CloseLib ( register struct RxsLib *rexxbase __asm("a6") )
{
    rexxbase->rl_Node.lib_OpenCnt--;
    return 0;
}

ULONG __g_lxa_rexxsyslib_ExtFuncLib ( void )
{
    return 0;
}

/* the private vectors of the 3.1 library (its RexxMast's interface) */
ULONG _rexxsyslib_Private ( void )
{
    PRIVATE_FUNCTION_ERROR("_rexxsyslib", "Private");
    return 0;
}

/*
 * Argstrings
 */

static UBYTE *new_argstring(CONST_STRPTR string, ULONG length)
{
    ULONG size = length + 9;   /* RexxArg header (8), text, NUL */
    struct RexxArg *ra;
    UBYTE hash = 0;
    ULONG i;

    ra = (struct RexxArg *)AllocMem(size, MEMF_PUBLIC | MEMF_CLEAR);
    if (!ra)
        return NULL;
    ra->ra_Size = size;
    ra->ra_Length = (UWORD)length;
    ra->ra_Flags = NSF_EXT | NSF_NOTNUM | NSF_STRING;
    for (i = 0; i < length; i++)
    {
        UBYTE c = string ? (UBYTE)string[i] : 0;
        ((UBYTE *)ra->ra_Buff)[i] = c;
        hash += c;
    }
    ((UBYTE *)ra->ra_Buff)[length] = 0;
    ra->ra_Hash = hash;
    return (UBYTE *)ra->ra_Buff;
}

static void free_argstring(UBYTE *argstring)
{
    struct RexxArg *ra;

    if (!argstring)
        return;
    ra = (struct RexxArg *)(argstring - 8);
    FreeMem(ra, ra->ra_Size);
}

UBYTE * _rexxsyslib_CreateArgstring ( register struct RxsLib *RexxBase __asm("a6"),
                                      register STRPTR string __asm("a0"),
                                      register ULONG length __asm("d0") )
{
    (void)RexxBase;
    return new_argstring(string, length);
}

void _rexxsyslib_DeleteArgstring ( register struct RxsLib *RexxBase __asm("a6"),
                                   register UBYTE *argstring __asm("a0") )
{
    (void)RexxBase;
    free_argstring(argstring);
}

ULONG _rexxsyslib_LengthArgstring ( register struct RxsLib *RexxBase __asm("a6"),
                                    register UBYTE *argstring __asm("a0") )
{
    (void)RexxBase;
    if (!argstring)
        return 0;
    return ((struct RexxArg *)(argstring - 8))->ra_Length;
}

/*
 * RexxMsg packets
 */

struct RexxMsg * _rexxsyslib_CreateRexxMsg ( register struct RxsLib *RexxBase __asm("a6"),
                                             register struct MsgPort *port __asm("a0"),
                                             register STRPTR extension __asm("a1"),
                                             register STRPTR host __asm("d0") )
{
    struct RexxMsg *rm;

    (void)RexxBase;
    rm = (struct RexxMsg *)AllocMem(sizeof(struct RexxMsg), MEMF_PUBLIC | MEMF_CLEAR);
    if (!rm)
        return NULL;
    rm->rm_Node.mn_Length = sizeof(struct RexxMsg);
    rm->rm_Node.mn_ReplyPort = port;
    rm->rm_FileExt = extension;
    rm->rm_CommAddr = host;
    return rm;
}

void _rexxsyslib_DeleteRexxMsg ( register struct RxsLib *RexxBase __asm("a6"),
                                 register struct RexxMsg *packet __asm("a0") )
{
    (void)RexxBase;
    if (packet)
        FreeMem(packet, packet->rm_Node.mn_Length ? packet->rm_Node.mn_Length : sizeof(struct RexxMsg));
}

void _rexxsyslib_ClearRexxMsg ( register struct RxsLib *RexxBase __asm("a6"),
                                register struct RexxMsg *msgptr __asm("a0"),
                                register ULONG count __asm("d0") )
{
    ULONG i;

    (void)RexxBase;
    if (!msgptr)
        return;
    if (count > MAXRMARG + 1)
        count = MAXRMARG + 1;
    for (i = 0; i < count; i++)
    {
        if (msgptr->rm_Args[i])
            free_argstring((UBYTE *)msgptr->rm_Args[i]);
        msgptr->rm_Args[i] = NULL;
    }
}

/* decimal text of a LONG; returns the length */
static ULONG long_to_text(LONG value, char *buf)
{
    char tmp[12];
    ULONG n = 0, len = 0;
    ULONG v = value < 0 ? (ULONG)-value : (ULONG)value;

    do
    {
        tmp[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v);
    if (value < 0)
        buf[len++] = '-';
    while (n)
        buf[len++] = tmp[--n];
    buf[len] = 0;
    return len;
}

LONG _rexxsyslib_FillRexxMsg ( register struct RxsLib *RexxBase __asm("a6"),
                               register struct RexxMsg *msgptr __asm("a0"),
                               register ULONG count __asm("d0"),
                               register ULONG mask __asm("d1") )
{
    UBYTE *made[MAXRMARG + 1];
    char num[12];
    ULONG i, len;

    (void)RexxBase;
    if (!msgptr)
        return 0;
    if (count > MAXRMARG + 1)
        count = MAXRMARG + 1;

    for (i = 0; i < count; i++)
    {
        made[i] = NULL;
        if (mask & (1UL << i))
        {
            len = long_to_text((LONG)msgptr->rm_Args[i], num);
            made[i] = new_argstring((CONST_STRPTR)num, len);
        }
        else if (msgptr->rm_Args[i])
        {
            const char *s = (const char *)msgptr->rm_Args[i];
            for (len = 0; s[len]; len++)
                ;
            made[i] = new_argstring((CONST_STRPTR)s, len);
        }
        else
            continue;

        if (!made[i])
        {
            /* out of memory: undo, the slots keep their values */
            while (i--)
                if (made[i])
                    free_argstring(made[i]);
            return 0;
        }
    }

    for (i = 0; i < count; i++)
        if (made[i])
            msgptr->rm_Args[i] = (STRPTR)made[i];
    return -1;
}

LONG _rexxsyslib_IsRexxMsg ( register struct RxsLib *RexxBase __asm("a6"),
                             register struct RexxMsg *msgptr __asm("a0") )
{
    const char *name;

    (void)RexxBase;
    if (!msgptr)
        return 0;
    name = msgptr->rm_Node.mn_Node.ln_Name;
    if (!name)
        return 0;
    return name[0] == 'R' && name[1] == 'E' && name[2] == 'X' && name[3] == 'X' && name[4] == 0 ? -1 : 0;
}

/*
 * The base lock (V36)
 */

void _rexxsyslib_LockRexxBase ( register struct RxsLib *RexxBase __asm("a6"),
                                register ULONG resource __asm("d0") )
{
    (void)resource;
    ObtainSemaphore(&g_rexx_sem);
    RexxBase->rl_ReadLock++;
}

void _rexxsyslib_UnlockRexxBase ( register struct RxsLib *RexxBase __asm("a6"),
                                  register ULONG resource __asm("d0") )
{
    (void)resource;
    if (RexxBase->rl_ReadLock)
        RexxBase->rl_ReadLock--;
    ReleaseSemaphore(&g_rexx_sem);
}

/*
 * The functions the include files of ARexx 1.x document (rexx/rxslib.i)
 * and 3.1's fd file calls private.  Programs of the time use them: Art
 * Department Professional reads its commands with StcToken() and
 * StrcmpU().  Registers and results as measured on 3.1 (probes
 * rexx/strings, rexx/nodes, rexx/doscalls).
 *
 * Several of them return more than D0, so all go through an entry that
 * hands the C function the four registers and loads them again; the
 * zero flag follows D0.
 */
struct Regs
{
    ULONG d0, d1;
    UBYTE *a0, *a1;
};

#define ENTRY(name)                                                         \
    void _rexxsyslib_##name ( void );                                       \
    __asm("       .text                                     \n"            \
          "       .align  2                                 \n"            \
          "       .globl  __rexxsyslib_" #name "            \n"            \
          "__rexxsyslib_" #name ":                          \n"            \
          "       movem.l %d0-%d1/%a0-%a1,-(%sp)            \n"            \
          "       move.l  %sp,%a0                           \n"            \
          "       jsr     _rxc_" #name "                    \n"            \
          "       movem.l (%sp)+,%d0-%d1/%a0-%a1            \n"            \
          "       tst.l   %d0                               \n"            \
          "       rts                                       \n");          \
    void __attribute__((used)) rxc_##name ( register struct Regs *r __asm("a0"), \
                                            register struct RxsLib *RexxBase __asm("a6") )

#define BLANK(c) (g_ctable[(UBYTE)(c)] & CTF_SPACE)
#define DIGIT(c) ((c) >= '0' && (c) <= '9')

static ULONG str_length(const UBYTE *s)
{
    ULONG n = 0;
    while (s[n])
        n++;
    return n;
}

static UBYTE to_upper(UBYTE c)
{
    if (g_ctable[c] & CTF_LOWER)
        return c & ~0x20;
    return c;
}

/* ---- error messages ---- */

/* a NexxStr with room for the text */
static const struct { LONG iv; UWORD length; UBYTE flags, hash; char text[36]; } g_messages[] =
{
    { 0, 26, 0x86, 0x38, "Undiagnosed internal error" },
    { 0, 17, 0x86, 0x85, "Program not found" },
    { 0, 16, 0x86, 0x46, "Execution halted" },
    { 0, 19, 0x86, 0xa0, "Insufficient memory" },
    { 0, 0, 0x86, 0x00, "" },
    { 0, 15, 0x86, 0xe7, "Unmatched quote" },
    { 0, 20, 0x86, 0x03, "Unterminated comment" },
    { 0, 0, 0x86, 0x00, "" },
    { 0, 18, 0x86, 0x2e, "Unrecognized token" },
    { 0, 34, 0x86, 0xd4, "Symbol or string >65535 characters" },
    { 0, 22, 0x86, 0x64, "Invalid message packet" },
    { 0, 20, 0x86, 0xc0, "Command string error" },
    { 0, 26, 0x86, 0x24, "Error return from function" },
    { 0, 26, 0x86, 0x20, "Host environment not found" },
    { 0, 27, 0x86, 0x74, "Requested library not found" },
    { 0, 18, 0x86, 0xf3, "Function not found" },
    { 0, 29, 0x86, 0x05, "Function did not return value" },
    { 0, 25, 0x86, 0xa1, "Wrong number of arguments" },
    { 0, 28, 0x86, 0xd3, "Invalid argument to function" },
    { 0, 17, 0x86, 0x90, "Invalid PROCEDURE" },
    { 0, 23, 0x86, 0xb7, "Unexpected THEN or WHEN" },
    { 0, 28, 0x86, 0x39, "Unexpected ELSE or OTHERWISE" },
    { 0, 34, 0x86, 0x82, "Unexpected BREAK, LEAVE or ITERATE" },
    { 0, 27, 0x86, 0x93, "Invalid statement in SELECT" },
    { 0, 24, 0x86, 0xb6, "Missing or multiple THEN" },
    { 0, 17, 0x86, 0xb4, "Missing OTHERWISE" },
    { 0, 25, 0x86, 0x27, "Missing or unexpected END" },
    { 0, 15, 0x86, 0xec, "Symbol mismatch" },
    { 0, 17, 0x86, 0x41, "Invalid DO syntax" },
    { 0, 23, 0x86, 0xa0, "Incomplete IF or SELECT" },
    { 0, 15, 0x86, 0x8d, "Label not found" },
    { 0, 15, 0x86, 0xe8, "Symbol expected" },
    { 0, 25, 0x86, 0xa0, "Symbol or string expected" },
    { 0, 15, 0x86, 0xec, "Invalid keyword" },
    { 0, 24, 0x86, 0x80, "Required keyword missing" },
    { 0, 21, 0x86, 0x6e, "Extraneous characters" },
    { 0, 16, 0x86, 0x57, "Keyword conflict" },
    { 0, 16, 0x86, 0x43, "Invalid template" },
    { 0, 0, 0x86, 0x00, "" },
    { 0, 22, 0x86, 0xbf, "Uninitialized variable" },
    { 0, 21, 0x86, 0xee, "Invalid variable name" },
    { 0, 18, 0x86, 0x37, "Invalid expression" },
    { 0, 22, 0x86, 0xaf, "Unbalanced parentheses" },
    { 0, 22, 0x86, 0x0b, "Expression nesting >32" },
    { 0, 25, 0x86, 0xf6, "Invalid expression result" },
    { 0, 19, 0x86, 0xb1, "Expression required" },
    { 0, 24, 0x86, 0x10, "Boolean value not 0 or 1" },
    { 0, 27, 0x86, 0xba, "Arithmetic conversion error" },
    { 0, 15, 0x86, 0xd0, "Invalid operand" },
};

ENTRY(ErrorMsg)
{
    BOOL known = r->d0 < sizeof(g_messages) / sizeof(g_messages[0]);

    (void)RexxBase;
    r->a0 = (UBYTE *)&g_messages[known ? r->d0 : 0];
    r->d0 = known ? -1 : 0;
}

/* ---- strings ---- */

/* the kind of symbol at the start of a string and its length */
ENTRY(IsSymbol)
{
    const UBYTE *s = r->a0;
    ULONG n = 0, type = 0x1d;           /* a simple symbol */

    (void)RexxBase;
    if (g_ctable[s[0]] & CTF_REXXSYM)
    {
        if (DIGIT(s[0]) || s[0] == '.')
            type = 0x1c;                /* a constant */
        while ((g_ctable[s[n]] & CTF_REXXSYM) ||
               (type == 0x1c && n && (s[n] == '+' || s[n] == '-') && (s[n - 1] | 0x20) == 'e'))
        {
            if (s[n] == '.' && type == 0x1d)
                type = 0x1e;            /* a compound symbol */
            n++;
        }
        if (type == 0x1e && s[n - 1] == '.')
        {
            ULONG i;
            for (i = 0; s[i] != '.'; i++)
                ;
            if (i == n - 1)
                type = 0x1f;            /* a stem */
        }
    }
    r->d0 = n ? type : 0;
    r->d1 = n;
}

/* D0 = the quote, D1 = length, A0 = where to go on, A1 = the token */
ENTRY(StcToken)
{
    UBYTE *s = r->a0;
    UBYTE quote = 0;

    (void)RexxBase;
    while (*s && BLANK(*s))
        s++;
    r->a1 = s;
    if (*s == '\'' || *s == '"')
    {
        quote = *s++;
        while (*s && (*s != quote || s[1] == quote))
            s += *s == quote ? 2 : 1;   /* a doubled quote is text */
    }
    else
        while (*s && !BLANK(*s))
            s++;
    r->d0 = quote;
    r->d1 = s - r->a1;
    if (*s)
        s++;                            /* the closing quote or one blank */
    r->a0 = s;
}

static LONG compare(const UBYTE *a, const UBYTE *b, ULONG n, BOOL upper)
{
    for (; n; n--, a++, b++)
    {
        UBYTE x = upper ? to_upper(*a) : *a, y = upper ? to_upper(*b) : *b;
        if (x != y)
            return (BYTE)x < (BYTE)y ? 1 : -1;
        if (!x)
            break;
    }
    return 0;
}

ENTRY(StrcmpN)
{
    (void)RexxBase;
    r->d0 = compare(r->a0, r->a1, r->d0, FALSE);
}

ENTRY(StrcmpU)
{
    (void)RexxBase;
    r->d0 = compare(r->a0, r->a1, r->d0, TRUE);
}

/* two string structures: -1 when they hold the same text */
ENTRY(CmpString)
{
    struct NexxStr *a = (struct NexxStr *)r->a0, *b = (struct NexxStr *)r->a1;
    ULONG i;

    (void)RexxBase;
    r->d0 = 0;
    if (a->ns_Length != b->ns_Length || a->ns_Hash != b->ns_Hash)
        return;
    for (i = 0; i < a->ns_Length; i++)
        if (a->ns_Buff[i] != b->ns_Buff[i])
            return;
    r->d0 = -1;
}

/* the copies go over NULs and return the hash (the sum of the bytes) */
ENTRY(StrcpyN)
{
    ULONG i;
    UBYTE hash = 0;

    (void)RexxBase;
    for (i = 0; i < r->d0; i++)
        hash += r->a0[i] = r->a1[i];
    r->d0 = hash;
}

ENTRY(StrcpyU)
{
    ULONG i;
    UBYTE hash = 0;

    (void)RexxBase;
    for (i = 0; i < r->d0; i++)
        hash += r->a0[i] = to_upper(r->a1[i]);
    r->d0 = hash;
}

ENTRY(StrcpyA)
{
    ULONG i;
    UBYTE hash = 0;

    (void)RexxBase;
    for (i = 0; i < r->d0; i++)
        hash += r->a0[i] = r->a1[i] & 0x7f;
    r->d0 = hash;
}

ENTRY(StrflipN)
{
    UBYTE *a = r->a0, *b = r->a0 + r->d0 - 1;

    (void)RexxBase;
    if (r->d0)
        for (; a < b; a++, b--)
        {
            UBYTE c = *a;
            *a = *b;
            *b = c;
        }
}

ENTRY(Strlen)
{
    (void)RexxBase;
    r->d0 = str_length(r->a0);
}

ENTRY(ToUpper)
{
    (void)RexxBase;
    r->d0 = (r->d0 & 0xffff0000) | to_upper((UBYTE)r->d0);
}

/* ---- numbers ---- */

/* digits up to the first that would overflow */
static ULONG scan_digits(const UBYTE *s, ULONG *value)
{
    ULONG v = 0, n = 0;

    while (DIGIT(s[n]) && (v < 214748364 || (v == 214748364 && s[n] <= '7')))
        v = v * 10 + (s[n++] - '0');
    *value = v;
    return n;
}

/* D0 = value, D1 = characters used */
ENTRY(CVa2i)
{
    const UBYTE *s = r->a0;
    ULONG v, sign = *s == '-' || *s == '+';

    (void)RexxBase;
    r->d1 = sign + scan_digits(s + sign, &v);
    r->d0 = *s == '-' ? -(LONG)v : (LONG)v;
}

static void put_number(struct Regs *r, BOOL zeros)
{
    char num[12];
    ULONG len = long_to_text((LONG)r->d0, num), digits = r->d1, i, n = 0;
    const char *d = num;
    UBYTE *out = r->a0;

    if (!digits)
        digits = len;
    if (*d == '-')
    {
        out[n++] = '-';
        d++;
        len--;
        digits--;
    }
    if (len > digits)
    {
        d += len - digits;              /* the last digits */
        len = digits;
    }
    if (zeros)
        for (i = len; i < digits; i++)
            out[n++] = '0';
    while (len--)
        out[n++] = *d++;
    out[n] = 0;
    r->d0 = n;
    r->a0 = out + n;
}

ENTRY(CVi2a)
{
    (void)RexxBase;
    put_number(r, FALSE);
}

ENTRY(CVi2az)
{
    (void)RexxBase;
    put_number(r, TRUE);
}

ENTRY(CVi2arg)
{
    char num[12];
    ULONG len = long_to_text((LONG)r->d0, num);

    (void)RexxBase;
    r->a0 = new_argstring((CONST_STRPTR)num, len);
    r->d0 = (ULONG)r->a0;
}

/* string structure to integer: D0 = error, D1 = value.  What was found
 * out is kept in the structure. */
ENTRY(CVs2i)
{
    struct NexxStr *ns = (struct NexxStr *)r->a0;
    const UBYTE *s = (const UBYTE *)ns->ns_Buff, *end = s + ns->ns_Length;
    ULONG v = 0, digits = 0;
    LONG scale = 0;
    BOOL neg = FALSE, point = FALSE, full = FALSE, cut = FALSE;

    (void)RexxBase;
    r->d0 = 47;
    if (ns->ns_Flags & NSF_NOTNUM)
        return;
    if (ns->ns_Flags & NSF_BINARY)
    {
        r->d0 = 0;
        r->d1 = ns->ns_Ivalue;
        return;
    }
    while (s < end && *s == ' ')
        s++;
    if (s < end && (*s == '-' || *s == '+'))
        neg = *s++ == '-';
    while (s < end && *s == ' ')
        s++;
    for (; s < end && (DIGIT(*s) || (*s == '.' && !point)); s++)
    {
        if (*s == '.')
        {
            point = TRUE;
            continue;
        }
        digits++;
        if (full || v > 214748364 || (v == 214748364 && *s > '7'))
        {
            full = TRUE;                /* 3.1 drops what does not fit */
            if (point && *s != '0')
                cut = TRUE;
            continue;
        }
        v = v * 10 + (*s - '0');
        if (point)
            scale--;
    }
    if (digits && s < end && (*s | 0x20) == 'e')
    {
        ULONG e, n;
        BOOL eneg = FALSE;
        s++;
        if (s < end && (*s == '-' || *s == '+'))
            eneg = *s++ == '-';
        n = scan_digits(s, &e);
        if (!n || e > 99999)
            digits = 0;
        s += n;
        scale += eneg ? -(LONG)e : (LONG)e;
    }
    while (s < end && *s == ' ')
        s++;
    if (!digits || s < end)
    {
        ns->ns_Flags |= NSF_NOTNUM;
        return;
    }
    for (; scale > 0 && v && !cut; scale--)
    {
        if (v > 214748364)
            cut = TRUE;
        v *= 10;
    }
    for (; scale < 0 && v && !cut; scale++)
    {
        if (v % 10)
            cut = TRUE;                 /* not a whole number */
        v /= 10;
    }
    if (cut || v > 0x7fffffff)
    {
        ns->ns_Flags |= NSF_NUMBER;
        return;
    }
    ns->ns_Ivalue = neg ? -(LONG)v : (LONG)v;
    ns->ns_Flags |= point ? NSF_NUMBER : NSF_NUMBER | NSF_BINARY | NSF_STRING;
    r->d0 = 0;
    r->d1 = ns->ns_Ivalue;
}

/* D0 = 0: binary digits, else hex digits; D1 = length */
ENTRY(CVc2x)
{
    UBYTE *out = r->a0;
    const UBYTE *s = r->a1;
    ULONG i, n = 0;
    int k;

    (void)RexxBase;
    for (i = 0; i < r->d1; i++)
        if (r->d0)
        {
            out[n++] = "0123456789ABCDEF"[s[i] >> 4];
            out[n++] = "0123456789ABCDEF"[s[i] & 15];
        }
        else
            for (k = 7; k >= 0; k--)
                out[n++] = '0' + (s[i] >> k & 1);
    r->d0 = 0;
    r->d1 = n;
}

/* blanks may stand between bytes; only the first group may be short */
ENTRY(CVx2c)
{
    UBYTE *out = r->a0;
    const UBYTE *s = r->a1;
    ULONG unit = r->d0 ? 2 : 8, shift = r->d0 ? 4 : 1, len = r->d1, i = 0, k, n = 0, v, have;
    BOOL first = TRUE;

    (void)RexxBase;
    r->d0 = 47;
    while (i < len)
    {
        if (s[i] == ' ')
        {
            i++;
            continue;
        }
        for (k = i; k < len && s[k] != ' '; k++)
        {
            UBYTE c = s[k] | 0x20;
            if (shift == 1 ? s[k] != '0' && s[k] != '1' : !DIGIT(s[k]) && (c < 'a' || c > 'f'))
                return;
        }
        have = (k - i) % unit;
        if (have && !first)
            return;
        first = FALSE;
        have = have ? unit - have : 0;
        for (v = 0; i < k; i++)
        {
            v = v << shift | (DIGIT(s[i]) ? s[i] - '0' : (s[i] | 0x20) - 'a' + 10);
            if (++have == unit)
            {
                out[n++] = v;
                v = have = 0;
            }
        }
    }
    r->d0 = 0;
    r->d1 = n;
}

/* ---- memory and lists ---- */

/* The environment of a program is its task block (lxa_rexxtask.h). */
static struct LxaRexxTask *task_of(APTR env)
{
    struct LxaRexxTask *t = (struct LxaRexxTask *)env;
    return t && t->magic == LXA_REXXTASK_MAGIC ? t : NULL;
}

/* memory of a program is freed when it ends */
static APTR get_space(APTR env, ULONG size)
{
    struct LxaRexxTask *t = task_of(env);
    struct LxaRexxMem *m;

    if (!t)
        return AllocMem(size, MEMF_PUBLIC | MEMF_CLEAR);
    size += sizeof(struct LxaRexxMem);
    m = (struct LxaRexxMem *)AllocMem(size, MEMF_PUBLIC | MEMF_CLEAR);
    if (!m)
        return NULL;
    m->size = size;
    Forbid();
    AddTail((struct List *)&t->mem, (struct Node *)&m->node);
    Permit();
    return m + 1;
}

ENTRY(GetSpace)
{
    (void)RexxBase;
    r->a0 = get_space(r->a0, r->d0);
    r->d0 = (ULONG)r->a0;
}

ENTRY(FreeSpace)
{
    struct LxaRexxMem *m = (struct LxaRexxMem *)r->a1 - 1;

    (void)RexxBase;
    if (!r->a1)
        return;
    if (!task_of(r->a0))
    {
        FreeMem(r->a1, r->d0);
        return;
    }
    Forbid();
    Remove((struct Node *)&m->node);
    Permit();
    FreeMem(m, m->size);
}

/* ---- variables of a program ----
 *
 * SetRexxVar() and GetRexxVar() of amiga.lib call these for a packet the
 * program sent: CurrentEnv (A0 = task block), then EnterSymbol (A0 =
 * environment, A1 = the name, or the stem when D0 is a compound name)
 * and SetValue (A1 = value, D0 = symbol), or FetchValue.  Names and
 * values are string structures.  The interpreter does the work: in its
 * own process, which waits for the host.
 */
ENTRY(CurrentEnv)
{
    (void)RexxBase;
    r->a0 = (UBYTE *)task_of(r->a0);
    r->d0 = (ULONG)r->a0;
}

static BOOL request(struct LxaRexxTask *t, struct LxaVarRequest *q)
{
    struct MsgPort *port;

    if (t->task == FindTask(NULL))      /* a function library */
    {
        register APTR a0 __asm("a0") = q;
        register APTR a1 __asm("a1") = (APTR)t->handle;
        register APTR d0 __asm("d0") = t->a4;
        __asm volatile("move.l %%a4,-(%%sp)\n\tmove.l %%d0,%%a4\n\tmove.l %%a0,-(%%sp)\n\t"
                       "jsr (%%a1)\n\taddq.l #4,%%sp\n\tmove.l (%%sp)+,%%a4"
                       : "+a"(a0), "+a"(a1), "+d"(d0) : : "d1", "cc", "memory");
        return TRUE;
    }
    port = CreateMsgPort();
    if (!port)
        return FALSE;
    q->m.mn_Node.ln_Type = NT_MESSAGE;
    q->m.mn_Node.ln_Name = NULL;
    q->m.mn_Length = sizeof(*q);
    q->m.mn_ReplyPort = port;
    PutMsg(t->port, &q->m);
    WaitPort(port);
    GetMsg(port);
    DeleteMsgPort(port);
    return TRUE;
}

/* the symbol is the structure with the whole name */
ENTRY(EnterSymbol)
{
    (void)RexxBase;
    if (!r->d0)
        r->d0 = (ULONG)r->a1;
}

ENTRY(SetValue)
{
    struct LxaRexxTask *t = task_of(r->a0);
    struct NexxStr *value = (struct NexxStr *)r->a1;
    struct LxaVarRequest q;

    (void)RexxBase;
    if (!t || !r->d0 || !value)
        return;
    q.set = TRUE;
    q.name = (struct NexxStr *)r->d0;
    q.value = (const char *)value->ns_Buff;
    q.length = value->ns_Length;
    request(t, &q);
}

/* A1 = value; D1 is set for a variable without one (the value is its name) */
ENTRY(FetchValue)
{
    struct LxaRexxTask *t = task_of(r->a0);
    struct NexxStr *name = (struct NexxStr *)(r->d0 ? (UBYTE *)r->d0 : r->a1), *ns;
    struct LxaVarRequest q;
    ULONG i;

    (void)RexxBase;
    r->a1 = (UBYTE *)name;
    r->d0 = (ULONG)name;
    r->d1 = 1;
    if (!t || !name)
        return;
    q.set = FALSE;
    q.name = name;
    q.value = NULL;
    if (!request(t, &q) || !q.value)
        return;
    ns = (struct NexxStr *)get_space(t, q.length + 9);
    if (!ns)
        return;
    ns->ns_Length = q.length;
    ns->ns_Flags = NSF_STRING;
    for (i = 0; i < q.length; i++)
        ns->ns_Hash += ns->ns_Buff[i] = q.value[i];
    r->a1 = (UBYTE *)ns;
    r->d0 = (ULONG)ns;
    r->d1 = 0;
}

ENTRY(ClearMem)
{
    ULONG i;

    (void)RexxBase;
    for (i = 0; i < ((r->d0 + 3) & ~3UL); i++)  /* whole long words */
        r->a0[i] = 0;
}

ENTRY(InitList)
{
    struct List *l = (struct List *)r->a0;

    (void)RexxBase;
    NEWLIST(l);
}

/* a node whose own function (an offset in the ARexx library) removes it */
static struct RexxRsrc *new_node(struct RxsLib *RexxBase, struct List *list, const UBYTE *name, ULONG size, LONG func)
{
    struct RexxRsrc *n = (struct RexxRsrc *)AllocMem(size, MEMF_PUBLIC | MEMF_CLEAR);

    if (!n)
        return NULL;
    n->rr_Size = size;
    if (name)
    {
        n->rr_Node.ln_Name = (char *)new_argstring((CONST_STRPTR)name, str_length(name));
        if (!n->rr_Node.ln_Name)
        {
            FreeMem(n, size);
            return NULL;
        }
    }
    if (func)
    {
        n->rr_Func = func;
        n->rr_Base = (APTR)RexxBase;
    }
    AddTail(list, &n->rr_Node);
    return n;
}

static void free_node(struct RexxRsrc *n)
{
    Remove(&n->rr_Node);
    free_argstring((UBYTE *)n->rr_Node.ln_Name);
    FreeMem(n, n->rr_Size);
}

static void call_node_function(struct RexxRsrc *n)
{
    register struct RexxRsrc *a0 __asm("a0") = n;
    register APTR a1 __asm("a1") = (UBYTE *)n->rr_Base + n->rr_Func;
    register APTR d0 __asm("d0") = n->rr_Base;

    __asm volatile("move.l %%a6,-(%%sp)\n\tmove.l %%d0,%%a6\n\tjsr (%%a1)\n\tmove.l (%%sp)+,%%a6"
                   : "+a"(a0), "+a"(a1), "+d"(d0) : : "d1", "cc", "memory");
}

static void remove_node(struct RexxRsrc *n)
{
    if (n->rr_Func && n->rr_Base)
        call_node_function(n);
    else
        free_node(n);
}

ENTRY(AddRsrcNode)
{
    r->a0 = (UBYTE *)new_node(RexxBase, (struct List *)r->a0, r->a1, r->d0, 0);
    r->d0 = (ULONG)r->a0;
}

ENTRY(FindRsrcNode)
{
    struct Node *n = ((struct List *)r->a0)->lh_Head;

    (void)RexxBase;
    for (; n->ln_Succ; n = n->ln_Succ)
    {
        const UBYTE *a = (const UBYTE *)n->ln_Name, *b = r->a1;
        if (!a || (r->d0 && n->ln_Type != (UBYTE)r->d0))
            continue;
        while (*a && *a == *b)
            a++, b++;
        if (*a == *b)
            break;
    }
    r->a0 = n->ln_Succ ? (UBYTE *)n : NULL;
    r->d0 = (ULONG)r->a0;
}

ENTRY(RemRsrcNode)
{
    (void)RexxBase;
    if (r->a0)
        remove_node((struct RexxRsrc *)r->a0);
}

ENTRY(RemRsrcList)
{
    struct List *l = (struct List *)r->a0;

    (void)RexxBase;
    while (l->lh_Head->ln_Succ)
        remove_node((struct RexxRsrc *)l->lh_Head);
}

/* the names of a list in one argstring */
ENTRY(ListNames)
{
    struct Node *n, *head = ((struct List *)r->a0)->lh_Head;
    ULONG len = 0, i;
    UBYTE *s;

    (void)RexxBase;
    for (n = head; n->ln_Succ; n = n->ln_Succ)
        len += (n->ln_Name ? str_length((UBYTE *)n->ln_Name) : 0) + (n != head);
    s = new_argstring(NULL, len);
    if (s)
        for (n = head, i = 0; n->ln_Succ; n = n->ln_Succ)
        {
            const UBYTE *p = (const UBYTE *)n->ln_Name;
            if (n != head)
                s[i++] = (UBYTE)r->d0;
            while (p && *p)
                s[i++] = *p++;
        }
    r->a0 = s;
    r->d0 = (ULONG)s;
}

#define NT_CLIP 5                       /* ln_Type of a clip */

ENTRY(AddClipNode)
{
    struct RexxRsrc *n = new_node(RexxBase, (struct List *)r->a0, r->a1, sizeof(struct RexxRsrc), -444);

    if (n)
    {
        n->rr_Node.ln_Type = NT_CLIP;
        n->rr_Arg1 = (LONG)new_argstring((CONST_STRPTR)r->d1, r->d0);
        if (!n->rr_Arg1)
        {
            free_node(n);
            n = NULL;
        }
    }
    r->a0 = (UBYTE *)n;
    r->d0 = (ULONG)n;
}

ENTRY(RemClipNode)
{
    struct RexxRsrc *n = (struct RexxRsrc *)r->a0;

    (void)RexxBase;
    if (n)
    {
        free_argstring((UBYTE *)n->rr_Arg1);
        free_node(n);
    }
}

/* ---- ports ---- */

static LONG init_port(struct MsgPort *port, UBYTE *name)
{
    port->mp_Node.ln_Type = NT_MSGPORT;
    port->mp_Node.ln_Pri = 0;
    port->mp_Node.ln_Name = (char *)name;
    port->mp_Flags = PA_SIGNAL;
    port->mp_SigBit = AllocSignal(-1);
    port->mp_SigTask = FindTask(NULL);
    NEWLIST(&port->mp_MsgList);
    return (BYTE)port->mp_SigBit;
}

static void free_port(struct MsgPort *port)
{
    port->mp_Node.ln_Type = 0xff;
    FreeSignal((BYTE)port->mp_SigBit);
}

ENTRY(InitPort)
{
    struct MsgPort *port = (struct MsgPort *)r->a0;

    (void)RexxBase;
    r->d0 = init_port(port, r->a1);
    r->a1 = (UBYTE *)port;
}

ENTRY(FreePort)
{
    (void)RexxBase;
    if (r->a0)
        free_port((struct MsgPort *)r->a0);
}

ENTRY(OpenPublicPort)
{
    struct RexxMsgPort *n = (struct RexxMsgPort *)new_node(RexxBase, (struct List *)r->a0, r->a1,
                                                           sizeof(struct RexxMsgPort), -204);
    if (n)
    {
        n->rmp_Node.rr_Node.ln_Type = 2;
        NEWLIST(&n->rmp_ReplyList);
        if (init_port(&n->rmp_Port, (UBYTE *)n->rmp_Node.rr_Node.ln_Name) == -1)
        {
            free_node(&n->rmp_Node);
            n = NULL;
        }
        else
            AddPort(&n->rmp_Port);
    }
    r->a0 = (UBYTE *)n;
    r->d0 = (ULONG)n;
}

ENTRY(ClosePublicPort)
{
    struct RexxMsgPort *n = (struct RexxMsgPort *)r->a0;
    struct Message *m;

    (void)RexxBase;
    if (!n)
        return;
    Forbid();
    RemPort(&n->rmp_Port);
    while ((m = GetMsg(&n->rmp_Port)))
        ReplyMsg(m);
    while ((m = (struct Message *)RemHead(&n->rmp_ReplyList)))
        ReplyMsg(m);
    Permit();
    free_port(&n->rmp_Port);
    free_node(&n->rmp_Node);
}

/* ---- buffered files ---- */

static BOOL fill(struct IoBuff *f)
{
    LONG n = Read((BPTR)f->iobDFH, f->iobArea, f->iobBct);

    f->iobRpt = f->iobArea;
    f->iobRct = n > 0 ? n : 0;
    return n > 0;
}

ENTRY(OpenF)
{
    LONG mode = (LONG)r->d0;
    struct IoBuff *f;
    BPTR fh;

    fh = Open((CONST_STRPTR)r->a1, mode == RXIO_WRITE ? MODE_NEWFILE : MODE_OLDFILE);
    r->d0 = 0;
    if (fh)
    {
        if (mode == RXIO_APPEND)
            Seek(fh, 0, OFFSET_END);
        f = (struct IoBuff *)new_node(RexxBase, (struct List *)r->a0, (UBYTE *)r->d1, sizeof(struct IoBuff), -342);
        if (!f)
            Close(fh);
        else
        {
            f->iobRpt = f->iobArea;
            f->iobDFH = (LONG)fh;
            f->iobNode.rr_Arg1 = (LONG)fh;
            f->iobBct = RXBUFFSZ;
            r->d0 = (ULONG)f;
        }
    }
    r->a0 = (UBYTE *)r->d0;
}

ENTRY(CloseF)
{
    struct IoBuff *f = (struct IoBuff *)r->a0;

    (void)RexxBase;
    r->d0 = 0;
    if (!f)
        return;
    if (f->iobDFH)
        Close((BPTR)f->iobDFH);
    r->d0 = f->iobNode.rr_Size;
    free_node(&f->iobNode);
}

/* one character, -1 at the end */
static LONG get_char(struct IoBuff *f)
{
    UBYTE *p;

    if (!f->iobRct && !fill(f))
        return -1;
    p = (UBYTE *)f->iobRpt;
    f->iobRpt = p + 1;
    f->iobRct--;
    return *p;
}

ENTRY(ReadF)
{
    (void)RexxBase;
    r->d0 = get_char((struct IoBuff *)r->a0);
}

/* a line without its end, D0 characters at most */
ENTRY(ReadStr)
{
    struct IoBuff *f = (struct IoBuff *)r->a0;
    ULONG n = 0;
    LONG c;

    (void)RexxBase;
    while (n < r->d0 && (c = get_char(f)) != -1 && c != '\n')
        r->a1[n++] = c;
    r->d0 = n;
}

ENTRY(WriteF)
{
    (void)RexxBase;
    r->d0 = r->d0 ? Write((BPTR)((struct IoBuff *)r->a0)->iobDFH, r->a1, r->d0) : 0;
}

/* returns the new position */
ENTRY(SeekF)
{
    struct IoBuff *f = (struct IoBuff *)r->a0;
    LONG offset = (LONG)r->d0, anchor = (LONG)r->d1;

    (void)RexxBase;
    if (anchor == RXIO_CURR)
        offset -= f->iobRct;            /* read ahead */
    f->iobRct = 0;
    f->iobRpt = f->iobArea;
    r->d0 = Seek((BPTR)f->iobDFH, offset, anchor) == -1 ? -1 : Seek((BPTR)f->iobDFH, 0, OFFSET_CURRENT);
}

/* lines for a console that can take them (ACTION_STACK, ACTION_QUEUE) */
static LONG to_console(struct Regs *r, LONG action)
{
    BPTR file = (BPTR)((struct IoBuff *)r->a0)->iobDFH;
    struct FileHandle *fh = (struct FileHandle *)BADDR(file);

    if (!fh || !fh->fh_Type || !IsInteractive(file))
        return 0;
    return DoPkt(fh->fh_Type, action, fh->fh_Args, (LONG)r->a1, (LONG)r->d0, 0, 0);
}

ENTRY(QueueF)
{
    (void)RexxBase;
    r->d0 = to_console(r, ACTION_QUEUE);
}

ENTRY(StackF)
{
    (void)RexxBase;
    r->d0 = to_console(r, ACTION_STACK);
}

ENTRY(ExistF)
{
    BPTR l = Lock((CONST_STRPTR)r->a0, ACCESS_READ);

    (void)RexxBase;
    if (l)
        UnLock(l);
    r->d0 = l ? -1 : 0;
}

/* ---- dos ---- */

ENTRY(DOSCommand)
{
    (void)RexxBase;
    r->d0 = Execute((CONST_STRPTR)r->a0, 0, (BPTR)r->a1);
}

ENTRY(DOSRead)
{
    (void)RexxBase;
    r->d0 = Read((BPTR)r->a0, r->a1, r->d0);
}

ENTRY(DOSWrite)
{
    (void)RexxBase;
    r->d0 = Write((BPTR)r->a0, r->a1, r->d0);
}

ENTRY(CreateDOSPkt)
{
    struct StandardPacket *p = (struct StandardPacket *)AllocMem(sizeof(*p), MEMF_PUBLIC | MEMF_CLEAR);

    (void)RexxBase;
    if (p)
    {
        p->sp_Msg.mn_Node.ln_Name = (char *)&p->sp_Pkt;
        p->sp_Pkt.dp_Link = &p->sp_Msg;
    }
    r->a0 = (UBYTE *)p;
    r->d0 = (ULONG)p;
}

ENTRY(DeleteDOSPkt)
{
    (void)RexxBase;
    if (r->a0)
        FreeMem(r->a0, sizeof(struct StandardPacket));
}

/* D0 = DT_DEV, DT_DIR or DT_VOL: an entry of the dos list */
ENTRY(FindDevice)
{
    static const ULONG flags[3] = { LDF_DEVICES, LDF_ASSIGNS, LDF_VOLUMES };
    struct DosList *dl;

    (void)RexxBase;
    if (r->d0 > 2)
    {
        r->d0 = 0;
        return;
    }
    dl = LockDosList(flags[r->d0] | LDF_READ);
    dl = FindDosEntry(dl, (CONST_STRPTR)r->a0, flags[r->d0]);
    UnLockDosList(flags[r->d0] | LDF_READ);
    r->d0 = (ULONG)dl;
    r->a0 = (UBYTE *)dl;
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

extern APTR              __g_lxa_rexxsyslib_FuncTab [];
extern struct MyDataInit __g_lxa_rexxsyslib_DataTab;
extern struct InitTable  __g_lxa_rexxsyslib_InitTab;
extern APTR              __g_lxa_rexxsyslib_EndResident;

static struct Resident __aligned ROMTag =
{
    RTC_MATCHWORD,                        // UWORD rt_MatchWord
    &ROMTag,                              // struct Resident *rt_MatchTag
    &__g_lxa_rexxsyslib_EndResident,      // APTR  rt_EndSkip
    RTF_AUTOINIT,                         // UBYTE rt_Flags
    VERSION,                              // UBYTE rt_Version
    NT_LIBRARY,                           // UBYTE rt_Type
    0,                                    // BYTE  rt_Pri
    &_g_rexxsyslib_ExLibName[0],          // char  *rt_Name
    &_g_rexxsyslib_ExLibID[0],            // char  *rt_IdString
    &__g_lxa_rexxsyslib_InitTab           // APTR  rt_Init
};

APTR __g_lxa_rexxsyslib_EndResident;
struct Resident *__lxa_rexxsyslib_ROMTag = &ROMTag;

struct InitTable __g_lxa_rexxsyslib_InitTab =
{
    (ULONG)               RXS_POSSIZE,
    (APTR              *) &__g_lxa_rexxsyslib_FuncTab[0],
    (APTR)                &__g_lxa_rexxsyslib_DataTab,
    (APTR)                __g_lxa_rexxsyslib_InitLib
};

/* Function table (rexxsyslib_lib.fd, V36): 16 reserved vectors, the
 * public functions from -126, private vectors and LockRexxBase /
 * UnlockRexxBase at -450/-456; 79 vectors (lib_NegSize 476). */
APTR __g_lxa_rexxsyslib_FuncTab [] =
{
    __g_lxa_rexxsyslib_OpenLib,          //   -6 Open
    __g_lxa_rexxsyslib_CloseLib,         //  -12 Close
    __g_lxa_rexxsyslib_ExpungeLib,       //  -18 Expunge
    __g_lxa_rexxsyslib_ExtFuncLib,       //  -24 Reserved
    _rexxsyslib_Private,                 //  -30 Private
    _rexxsyslib_Private,                 //  -36 Private
    _rexxsyslib_Private,                 //  -42 Private
    _rexxsyslib_Private,                 //  -48 Private
    _rexxsyslib_Private,                 //  -54 Private
    _rexxsyslib_Private,                 //  -60 Private
    _rexxsyslib_EnterSymbol,             //  -66 EnterSymbol
    _rexxsyslib_FetchValue,              //  -72 FetchValue
    _rexxsyslib_Private,                 //  -78 Private
    _rexxsyslib_SetValue,                //  -84 SetValue
    _rexxsyslib_Private,                 //  -90 Private
    _rexxsyslib_ErrorMsg,                // -96 ErrorMsg
    _rexxsyslib_IsSymbol,                // -102 IsSymbol
    _rexxsyslib_CurrentEnv,              // -108 CurrentEnv
    _rexxsyslib_GetSpace,                // -114 GetSpace
    _rexxsyslib_FreeSpace,               // -120 FreeSpace
    _rexxsyslib_CreateArgstring,         // -126 CreateArgstring
    _rexxsyslib_DeleteArgstring,         // -132 DeleteArgstring
    _rexxsyslib_LengthArgstring,         // -138 LengthArgstring
    _rexxsyslib_CreateRexxMsg,           // -144 CreateRexxMsg
    _rexxsyslib_DeleteRexxMsg,           // -150 DeleteRexxMsg
    _rexxsyslib_ClearRexxMsg,            // -156 ClearRexxMsg
    _rexxsyslib_FillRexxMsg,             // -162 FillRexxMsg
    _rexxsyslib_IsRexxMsg,               // -168 IsRexxMsg
    _rexxsyslib_AddRsrcNode,             // -174 AddRsrcNode
    _rexxsyslib_FindRsrcNode,            // -180 FindRsrcNode
    _rexxsyslib_RemRsrcList,             // -186 RemRsrcList
    _rexxsyslib_RemRsrcNode,             // -192 RemRsrcNode
    _rexxsyslib_OpenPublicPort,          // -198 OpenPublicPort
    _rexxsyslib_ClosePublicPort,         // -204 ClosePublicPort
    _rexxsyslib_ListNames,               // -210 ListNames
    _rexxsyslib_ClearMem,                // -216 ClearMem
    _rexxsyslib_InitList,                // -222 InitList
    _rexxsyslib_InitPort,                // -228 InitPort
    _rexxsyslib_FreePort,                // -234 FreePort
    _rexxsyslib_CmpString,               // -240 CmpString
    _rexxsyslib_StcToken,                // -246 StcToken
    _rexxsyslib_StrcmpN,                 // -252 StrcmpN
    _rexxsyslib_StrcmpU,                 // -258 StrcmpU
    _rexxsyslib_StrcpyA,                 // -264 StrcpyA
    _rexxsyslib_StrcpyN,                 // -270 StrcpyN
    _rexxsyslib_StrcpyU,                 // -276 StrcpyU
    _rexxsyslib_StrflipN,                // -282 StrflipN
    _rexxsyslib_Strlen,                  // -288 Strlen
    _rexxsyslib_ToUpper,                 // -294 ToUpper
    _rexxsyslib_CVa2i,                   // -300 CVa2i
    _rexxsyslib_CVi2a,                   // -306 CVi2a
    _rexxsyslib_CVi2arg,                 // -312 CVi2arg
    _rexxsyslib_CVi2az,                  // -318 CVi2az
    _rexxsyslib_CVc2x,                   // -324 CVc2x
    _rexxsyslib_CVx2c,                   // -330 CVx2c
    _rexxsyslib_OpenF,                   // -336 OpenF
    _rexxsyslib_CloseF,                  // -342 CloseF
    _rexxsyslib_ReadStr,                 // -348 ReadStr
    _rexxsyslib_ReadF,                   // -354 ReadF
    _rexxsyslib_WriteF,                  // -360 WriteF
    _rexxsyslib_SeekF,                   // -366 SeekF
    _rexxsyslib_QueueF,                  // -372 QueueF
    _rexxsyslib_StackF,                  // -378 StackF
    _rexxsyslib_ExistF,                  // -384 ExistF
    _rexxsyslib_DOSCommand,              // -390 DOSCommand
    _rexxsyslib_DOSRead,                 // -396 DOSRead
    _rexxsyslib_DOSWrite,                // -402 DOSWrite
    _rexxsyslib_CreateDOSPkt,            // -408 CreateDOSPkt
    _rexxsyslib_DeleteDOSPkt,            // -414 DeleteDOSPkt
    _rexxsyslib_Private,                 // -420 Private
    _rexxsyslib_Private,                 // -426 Private
    _rexxsyslib_FindDevice,              // -432 FindDevice
    _rexxsyslib_AddClipNode,             // -438 AddClipNode
    _rexxsyslib_RemClipNode,             // -444 RemClipNode
    _rexxsyslib_LockRexxBase,            // -450 LockRexxBase
    _rexxsyslib_UnlockRexxBase,          // -456 UnlockRexxBase
    _rexxsyslib_Private,                 // -462 Private
    _rexxsyslib_Private,                 // -468 Private
    _rexxsyslib_CVs2i,                   // -474 CVs2i
    (APTR) ((LONG)-1)
};

struct MyDataInit __g_lxa_rexxsyslib_DataTab =
{
    /* ln_Type      */ INITBYTE(OFFSET(Node,         ln_Type),      NT_LIBRARY),
    /* ln_Name      */ 0x80, (UBYTE) (ULONG) OFFSET(Node,    ln_Name), (ULONG) &_g_rexxsyslib_ExLibName[0],
    /* lib_Flags    */ INITBYTE(OFFSET(Library,      lib_Flags),    LIBF_SUMUSED|LIBF_CHANGED),
    /* lib_Version  */ INITWORD(OFFSET(Library,      lib_Version),  VERSION),
    /* lib_Revision */ INITWORD(OFFSET(Library,      lib_Revision), REVISION),
    /* lib_IdString */ 0x80, (UBYTE) (ULONG) OFFSET(Library, lib_IdString), (ULONG) &_g_rexxsyslib_ExLibID[0],
    (ULONG) 0
};
