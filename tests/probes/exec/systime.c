/*
 * Probe: whether the system time only moves forward and is unique per
 * call.  Programs take GetSysTime() differences to time things and as
 * unique values (AROS fixed the same for m68k programs: timer.device
 * monotonic).  Calls GetSysTime(), TR_GETSYSTIME and ReadEClock() many
 * times back to back and counts repeated and backward values.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <devices/timer.h>
#include <clib/exec_protos.h>
#include <clib/timer_protos.h>
#include <inline/exec.h>
#include <inline/timer.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct Device *TimerBase = NULL;

#define N 2000

static int cmp(const struct timeval *a, const struct timeval *b)
{
    if (a->tv_secs != b->tv_secs)
        return a->tv_secs < b->tv_secs ? -1 : 1;
    if (a->tv_micro != b->tv_micro)
        return a->tv_micro < b->tv_micro ? -1 : 1;
    return 0;
}

static void report(const char *what, int same, int back, int badmicro)
{
    probe_s(what);
    probe_s(": repeated ");
    probe_dec(same);
    probe_s(", backward ");
    probe_dec(back);
    probe_s(", tv_micro out of range ");
    probe_dec(badmicro);
    probe_ch('\n');
}

int main(void)
{
    struct MsgPort *port = CreateMsgPort();
    struct timerequest *tr;
    struct timeval prev, cur;
    struct EClockVal e0, e1;
    int i, same, back, bad;

    if (!port)
        return 20;
    tr = (struct timerequest *)CreateIORequest(port, sizeof(*tr));
    if (!tr || OpenDevice((STRPTR)"timer.device", UNIT_MICROHZ, (struct IORequest *)tr, 0))
        return 20;
    TimerBase = tr->tr_node.io_Device;

    same = back = bad = 0;
    GetSysTime(&prev);
    for (i = 0; i < N; i++) {
        GetSysTime(&cur);
        if (cur.tv_micro >= 1000000)
            bad++;
        switch (cmp(&cur, &prev)) {
        case 0: same++; break;
        case -1: back++; break;
        }
        prev = cur;
    }
    report("GetSysTime x2000", same, back, bad);

    same = back = bad = 0;
    tr->tr_node.io_Command = TR_GETSYSTIME;
    DoIO((struct IORequest *)tr);
    prev = tr->tr_time;
    for (i = 0; i < N / 4; i++) {
        tr->tr_node.io_Command = TR_GETSYSTIME;
        DoIO((struct IORequest *)tr);
        cur = tr->tr_time;
        if (cur.tv_micro >= 1000000)
            bad++;
        switch (cmp(&cur, &prev)) {
        case 0: same++; break;
        case -1: back++; break;
        }
        prev = cur;
    }
    report("TR_GETSYSTIME x500", same, back, bad);

    same = back = 0;
    ReadEClock(&e0);
    for (i = 0; i < N; i++) {
        ReadEClock(&e1);
        if (e1.ev_hi == e0.ev_hi && e1.ev_lo == e0.ev_lo)
            same++;
        else if (e1.ev_hi < e0.ev_hi || (e1.ev_hi == e0.ev_hi && e1.ev_lo < e0.ev_lo))
            back++;
        e0 = e1;
    }
    report("ReadEClock x2000", same, back, 0);

    CloseDevice((struct IORequest *)tr);
    DeleteIORequest((struct IORequest *)tr);
    DeleteMsgPort(port);
    return 0;
}
