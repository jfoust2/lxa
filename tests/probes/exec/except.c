/*
 * Probe: task exceptions (SetExcept, tc_ExceptCode).  What the handler gets
 * and sees, what its result does, nesting, and an exception that arrives
 * while the task waits.
 */
#include <exec/types.h>
#include <exec/tasks.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static struct Task *me;
static ULONG base;              /* the first of the allocated signals */
static volatile ULONG calls, got[8], recvd[8], exc[8], data[8], res[8], idn[8];
static volatile int nest, depth, maxdepth;
static ULONG mask;              /* what the handler returns: signals & mask */

static ULONG handler(register ULONG sigs __asm("d0"), register APTR d __asm("a1"))
{
    ULONG n = calls++;

    if (n < 8) {
        got[n] = sigs;
        recvd[n] = me->tc_SigRecvd;
        exc[n] = me->tc_SigExcept;
        data[n] = (ULONG)d;
        idn[n] = (UBYTE)SysBase->IDNestCnt;
    }
    if (++depth > maxdepth)
        maxdepth = depth;
    if (nest) {
        nest = 0;
        Signal(me, base << 1);
        Signal(me, base);
    }
    depth--;
    return sigs & mask;
}

/* signals as "+0+1" relative to the first allocated one */
static void sg(ULONG v)
{
    int i, any = 0;

    for (i = 0; i < 4; i++)
        if (v & (base << i)) {
            probe_ch('+');
            probe_dec(i);
            any = 1;
        }
    if (!any)
        probe_s("none");
}

static void show(const char *t)
{
    ULONG i;

    probe_s(t);
    probe_s(": calls ");
    probe_dec(calls);
    probe_s(", depth ");
    probe_dec(maxdepth);
    probe_s(", left in recvd ");
    sg(me->tc_SigRecvd);
    probe_s(", except ");
    sg(me->tc_SigExcept);
    probe_ch('\n');
    for (i = 0; i < calls && i < 8; i++) {
        probe_s("  got ");
        sg(got[i]);
        probe_s(" recvd ");
        sg(recvd[i]);
        probe_s(" except ");
        sg(exc[i]);
        probe_s(" data ");
        probe_hex(data[i], 8);
        probe_s(" nest ");
        probe_dec((BYTE)idn[i]);
        probe_ch('\n');
    }
    calls = 0;
    maxdepth = 0;
    SetSignal(0, base * 15);
}

static UBYTE cstack[4096];
static struct Task child;

static void child_code(void)
{
    Signal(me, base);
    Signal(me, base << 3);
    Wait(0);
}

int main(void)
{
    BYTE s[4];
    int i;
    ULONG old, r;
    APTR oc, od;

    me = FindTask(NULL);
    for (i = 0; i < 4; i++)
        s[i] = AllocSignal(-1);
    for (i = 1; i < 4; i++)
        if (s[i] != s[0] - i && s[i] != s[0] + i)
            probe_s("signals not in a row\n");
    base = 1UL << (s[3] < s[0] ? s[3] : s[0]);
    probe_s("tc_ExceptCode at first ");
    probe_s(me->tc_ExceptCode ? "set" : "0");
    probe_s(", tc_SigExcept ");
    probe_hex(me->tc_SigExcept, 8);
    probe_ch('\n');
    oc = me->tc_ExceptCode;
    od = me->tc_ExceptData;
    me->tc_ExceptCode = (APTR)handler;
    me->tc_ExceptData = (APTR)0x12345678;

    mask = ~0;
    old = SetExcept(base | (base << 1), base * 15);
    probe_s("SetExcept returned ");
    sg(old);
    probe_ch('\n');
    Signal(me, base);
    show("one signal");
    Signal(me, base | (base << 1) | (base << 2));
    show("two of three signals");
    Forbid();
    Signal(me, base);
    probe_s("in Forbid: calls ");
    probe_dec(calls);
    probe_ch('\n');
    Permit();
    show("after Permit");
    Disable();
    Signal(me, base);
    probe_s("in Disable: calls ");
    probe_dec(calls);
    probe_ch('\n');
    Enable();
    show("after Enable");
    SetSignal(base, base);
    show("SetSignal");
    nest = 1;
    Signal(me, base);
    show("signals in the handler");
    mask = 0;
    Signal(me, base);
    show("handler returns 0");
    Signal(me, base);
    show("again");
    mask = ~0;
    SetExcept(0, ~0UL);
    Signal(me, base << 1);
    r = SetExcept(base << 1, base << 1);
    show("SetExcept with the signal pending");
    probe_s("returned ");
    sg(r);
    probe_ch('\n');

    /* another task signals this one while it waits */
    child.tc_Node.ln_Type = NT_TASK;
    child.tc_Node.ln_Pri = -1;
    child.tc_Node.ln_Name = "probe child";
    child.tc_SPLower = cstack;
    child.tc_SPUpper = cstack + sizeof cstack;
    child.tc_SPReg = cstack + sizeof cstack;
    child.tc_MemEntry.lh_Head = (struct Node *)&child.tc_MemEntry.lh_Tail;
    child.tc_MemEntry.lh_TailPred = (struct Node *)&child.tc_MemEntry.lh_Head;
    SetExcept(base, base * 15);
    AddTask(&child, (APTR)child_code, NULL);
    r = Wait(base << 3);
    probe_s("Wait returned ");
    sg(r);
    probe_ch('\n');
    show("while waiting");
    Forbid();
    RemTask(&child);
    Permit();

    SetExcept(0, ~0UL);
    me->tc_ExceptCode = oc;
    me->tc_ExceptData = od;
    for (i = 0; i < 4; i++)
        FreeSignal(s[i]);
    return 0;
}
