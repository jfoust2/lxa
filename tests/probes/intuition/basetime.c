/*
 * Probe: IntuitionBase->Seconds/Micros and CurrentTime() while nobody
 * touches mouse or keyboard. The time follows input.device's timer events.
 * Fish 346 CassEti (GFA-Basic): PAUSE waits until IntuitionBase's time has
 * moved on.
 */
#include <exec/execbase.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <devices/timer.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include <clib/timer_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase;
struct Library *GfxBase;
struct Device *TimerBase;

static ULONG diff(ULONG s1, ULONG m1, ULONG s0, ULONG m0)
{
    return (s1 - s0) * 1000000 + m1 - m0;
}

int main(void)
{
    static struct timerequest tr;
    volatile struct IntuitionBase *ib;
    ULONG s0, m0, s, m, cs, cm, n, wrong = 0, behind = 0, k;
    static UWORD hist[12];
    struct timeval now, end;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase || OpenDevice("timer.device", UNIT_VBLANK, (struct IORequest *)&tr, 0))
        return 20;
    TimerBase = tr.tr_node.io_Device;
    ib = IntuitionBase;
    Delay(25);

    P_SECTION("two seconds of waiting");
    s0 = ib->Seconds; m0 = ib->Micros;
    Delay(100);
    n = diff(ib->Seconds, ib->Micros, s0, m0);
    probe_s("the time moved by "); probe_dec((n + 100000) / 200000); probe_s(" x 0.2 s\n");

    P_SECTION("steps in two seconds of polling");
    s0 = ib->Seconds; m0 = ib->Micros;
    GetSysTime(&end); end.tv_secs += 2;
    n = 0;
    do {
        Forbid();
        s = ib->Seconds; m = ib->Micros;
        CurrentTime(&cs, &cm);
        GetSysTime(&now);
        Permit();
        if (cs != s || cm != m) wrong++;
        if (diff(now.tv_secs, now.tv_micro, s, m) > 160000) behind++;
        if (s != s0 || m != m0) {
            if (n) {    /* in 1/50 s */
                k = (diff(s, m, s0, m0) + 10000) / 20000;
                hist[k > 11 ? 11 : k]++;
            }
            s0 = s; m0 = m; n++;
        }
        WaitTOF();
    } while (now.tv_secs < end.tv_secs || (now.tv_secs == end.tv_secs && now.tv_micro < end.tv_micro));
    for (k = 0; k < 12; k++)
        if (hist[k] > 2) { probe_s("steps of "); probe_dec(k); probe_s("/50 s\n"); }
    probe_s("more than 0.16 s behind GetSysTime(): "); probe_dec(behind); probe_ch('\n');
    probe_s("CurrentTime() is IntuitionBase's time: "); probe_dec(wrong == 0); probe_ch('\n');
    CloseDevice((struct IORequest *)&tr);
    probe_flush();
    return 0;
}
