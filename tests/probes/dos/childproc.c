/*
 * Probe: what a child process and a command run with RunCommand() see.
 *  - CreateNewProc(NP_StackSize): tc_SPLower/tc_SPUpper, pr_StackSize and
 *    pr_StackBase of the child (AROS PR 2647: programs read pr_StackSize
 *    and size their own children from it);
 *  - RunCommand(): the command's IoErr() reaches the caller, and a command
 *    that does not set it leaves the caller's (AROS PR 2353).
 * The probe runs itself as the command: "childproc ioerr N" sets IoErr N
 * (unless 0) and returns 5.
 */
#include <exec/types.h>
#include <exec/tasks.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <string.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static struct Task *parent;
static volatile ULONG c_span, c_stacksize, c_sp_gap, c_base_is_upper, c_base_is_lower, c_done;

static void child(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    ULONG sp;

    __asm volatile ("move.l sp,%0" : "=d"(sp));
    c_span = (ULONG)me->pr_Task.tc_SPUpper - (ULONG)me->pr_Task.tc_SPLower;
    c_stacksize = me->pr_StackSize;
    c_sp_gap = (ULONG)me->pr_Task.tc_SPUpper - sp;
    c_base_is_upper = BADDR(me->pr_StackBase) == me->pr_Task.tc_SPUpper;
    c_base_is_lower = BADDR(me->pr_StackBase) == me->pr_Task.tc_SPLower;
    Forbid();
    c_done = 1;
    Signal(parent, SIGBREAKF_CTRL_F);
}

static void try_stack(LONG size)
{
    c_done = 0;
    SetSignal(0, SIGBREAKF_CTRL_F);
    if (!CreateNewProcTags(NP_Entry, (ULONG)child, NP_StackSize, size,
                           NP_Name, (ULONG)"childproc child", TAG_DONE)) {
        probe_s("CreateNewProc failed\n");
        return;
    }
    while (!c_done)
        Wait(SIGBREAKF_CTRL_F);
    probe_s("NP_StackSize ");
    probe_dec(size);
    probe_s(": SPUpper-SPLower ");
    probe_dec(c_span);
    probe_s(", pr_StackSize ");
    probe_dec(c_stacksize);
    probe_s(", pr_StackBase ");
    probe_s(c_base_is_upper ? "= SPUpper" : c_base_is_lower ? "= SPLower" : "other");
    probe_s(", SP at entry within 64 bytes of SPUpper ");
    probe_s(c_sp_gap <= 64 ? "yes" : "no");
    probe_ch('\n');
}

static void try_run(BPTR seg, const char *args, LONG before)
{
    LONG rc;
    char line[32];
    int n = (int)strlen(args);

    memcpy(line, args, n);
    line[n++] = '\n';
    line[n] = 0;
    SetIoErr(before);
    rc = RunCommand(seg, 8000, (STRPTR)line, n);
    probe_s("RunCommand \"");
    probe_s(args);
    probe_s("\" with IoErr ");
    probe_dec(before);
    probe_s(": rc ");
    probe_dec(rc);
    probe_s(", IoErr ");
    probe_dec(IoErr());
    probe_ch('\n');
}

int main(int argc, char **argv)
{
    char name[256];
    BPTR seg;

    if (argc == 3 && !strcmp(argv[1], "ioerr")) {
        LONG v = 0;
        const char *s = argv[2];
        while (*s >= '0' && *s <= '9')
            v = v * 10 + (*s++ - '0');
        if (v)
            SetIoErr(v);
        return 5;
    }

    parent = FindTask(NULL);
    P_SECTION("CreateNewProc");
    try_stack(4000);
    try_stack(10000);
    try_stack(4002);

    P_SECTION("RunCommand");
    if (!GetProgramName((STRPTR)name, sizeof(name)) || !(seg = LoadSeg((STRPTR)name))) {
        probe_s("cannot load myself\n");
        return 0;
    }
    try_run(seg, "ioerr 77", 123);
    try_run(seg, "ioerr 0", 123);
    try_run(seg, "ioerr 0", 0);
    UnLoadSeg(seg);
    return 0;
}
