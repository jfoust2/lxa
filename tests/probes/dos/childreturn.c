/*
 * Probe: pr_ReturnAddr of a child process, and how a child ends.
 *  - what the field holds at entry, relative to the entry sp;
 *  - a child that returns ends normally whatever it stored there (Lattice C
 *    4.0's lc starts lc1, lc2 and blink with a stub that puts the address
 *    of its own code into it);
 *  - Exit() in a child unwinds through it.
 */
#include <exec/types.h>
#include <exec/tasks.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static volatile ULONG r_addr, r_sp, r_at, r_below, r_ret;
static volatile LONG x_rc, x_called;

/* a4 is not used; the registers at entry are saved before any C code */
extern void child_entry(void);
__asm(".text\n.even\n.globl _child_entry\n_child_entry:\n"
      "   movel sp,_r_sp\n   movel sp@,_r_ret\n"
      "   movel sp@(4),d0\n"
      "   movel 4:w,a0\n   movel a0@(276),a0\n   movel a0@(176),a1\n"
      "   movel a1,_r_addr\n   movel a1,d1\n   beqs 1f\n"
      "   movel a1@,_r_at\n   movel a1@(-4),_r_below\n"
      "1: jmp _child_c\n");

static volatile int how;

LONG child_c(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);

    switch (how)
    {
        case 1: me->pr_ReturnAddr = (APTR)child_c; break;
        case 2: me->pr_ReturnAddr = NULL; break;
        case 3: Exit(7); break;
    }
    return 5;
}

static LONG exit_code(register LONG rc __asm("d0"), register LONG data __asm("d1"))
{
    x_rc = rc;
    x_called = data;
    return rc;
}

static void try(int h, const char *what)
{
    int i;
    how = h;
    x_rc = -1;
    x_called = 0;
    if (!CreateNewProcTags(NP_Entry, (ULONG)child_entry, NP_StackSize, 8000,
                           NP_ExitCode, (ULONG)exit_code, NP_ExitData, 42,
                           NP_Name, (ULONG)"childreturn child", TAG_DONE))
    {
        probe_s("CreateNewProc failed\n");
        return;
    }
    for (i = 0; i < 50 && FindTask((STRPTR)"childreturn child"); i++)
        Delay(1);
    probe_s(what);
    probe_s(": ended ");
    probe_s(FindTask((STRPTR)"childreturn child") ? "no" : "yes");
    probe_s(", exit code routine: data ");
    probe_dec(x_called);
    probe_s(", rc ");
    probe_dec(x_rc);
    probe_ch('\n');
}

int main(void)
{
    try(0, "child returns 5");
    P_BOOL("pr_ReturnAddr set", r_addr != 0);
    P_LONG("pr_ReturnAddr - entry sp", (LONG)r_addr - (LONG)r_sp);
    P_BOOL("(pr_ReturnAddr) = stack size", r_at == 8000);
    P_BOOL("-4(pr_ReturnAddr) = return address at entry", r_below == r_ret);
    try(1, "child stores a code address, returns 5");
    try(2, "child stores NULL, returns 5");
    try(3, "child calls Exit(7)");
    return 0;
}
