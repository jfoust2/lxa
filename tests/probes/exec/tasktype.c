/*
 * Probe: a task added with ln_Type left 0 (HandShake 2.20, Fish 449): does
 * AddTask() set the type, and do Signal(), PutMsg(), FindTask(),
 * SetTaskPri(), SetSignal() and Cause of it work all the same?
 */
#include <exec/tasks.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

static struct Task t;
static struct MsgPort port;
static struct Message msg;
static volatile LONG step, got, answered;
static struct Task *parent;

static void child(void)
{
    step = 1;
    got = Wait(SIGBREAKF_CTRL_C);
    step = 2;
    port.mp_SigTask = FindTask(NULL);
    WaitPort(&port);
    if (GetMsg(&port)) answered = 1;
    step = 3;
    Signal(parent, SIGBREAKF_CTRL_F);
    Wait(0);
}

int main(void)
{
    UBYTE types[] = { 0, NT_TASK, NT_PROCESS, 77 };
    WORD i;

    parent = FindTask(NULL);
    port.mp_Node.ln_Type = NT_MSGPORT; port.mp_Flags = PA_SIGNAL; port.mp_SigBit = SIGBREAKB_CTRL_D;
    for (i = 0; i < 4; i++) {
        UBYTE *stack = AllocMem(4096, MEMF_PUBLIC | MEMF_CLEAR), *p = (UBYTE *)&t;
        WORD k;
        for (k = 0; k < (WORD)sizeof(t); k++) p[k] = 0;
        port.mp_MsgList.lh_Head = (struct Node *)&port.mp_MsgList.lh_Tail; port.mp_MsgList.lh_Tail = NULL; port.mp_MsgList.lh_TailPred = (struct Node *)&port.mp_MsgList.lh_Head;
        step = got = answered = 0;
        t.tc_Node.ln_Type = types[i]; t.tc_Node.ln_Name = "probe child"; t.tc_Node.ln_Pri = 1;
        t.tc_SPLower = stack; t.tc_SPUpper = stack + 4096; t.tc_SPReg = stack + 4096;
        probe_s("type "); probe_dec(types[i]);
        AddTask(&t, (APTR)child, NULL);
        probe_s(": after AddTask "); probe_dec(t.tc_Node.ln_Type); probe_s(" step "); probe_dec(step);
        probe_s(" found "); probe_dec(FindTask((STRPTR)"probe child") == &t);
        Signal(&t, SIGBREAKF_CTRL_C); Delay(2);
        probe_s(" | signalled: step "); probe_dec(step); probe_ch(' '); probe_hex(got, 4);
        PutMsg(&port, &msg); Delay(2);
        probe_s(" | message: step "); probe_dec(step); probe_s(" taken "); probe_dec(answered);
        probe_s(" | old pri "); probe_dec(SetTaskPri(&t, 2));
        probe_s(" type now "); probe_dec(t.tc_Node.ln_Type); probe_ch('\n');
        RemTask(&t);
        FreeMem(stack, 4096);
    }
    return 0;
}
