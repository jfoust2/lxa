/*
 * Probe: how often IDCMP_INTUITICKS arrive when every tick is replied at
 * once, and what their time stamps are: IntuitionBase's time. Prints the
 * common distances in frames.
 */
#include <exec/execbase.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase;
struct Library *GfxBase;
extern struct ExecBase *SysBase;

int main(void)
{
    static UWORD hist[16];
    struct Window *w;
    struct IntuiMessage *im;
    ULONG s0 = 0, m0 = 0, n, k, same = 0, frame;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 30, WA_Top, 20, WA_Width, 200, WA_Height, 50,
                       WA_Flags, WFLG_ACTIVATE, WA_IDCMP, IDCMP_INTUITICKS, TAG_END);
    if (!w)
        return 20;
    frame = 1000000 / SysBase->VBlankFrequency;
    for (n = 0; n < 24; ) {
        WaitPort(w->UserPort);
        while ((im = (struct IntuiMessage *)GetMsg(w->UserPort))) {
            if (n >= 4) {
                k = ((im->Seconds - s0) * 1000000 + im->Micros - m0 + frame / 2) / frame;
                hist[k > 15 ? 15 : k]++;
            }
            Forbid();
            if (im->Seconds == IntuitionBase->Seconds && im->Micros == IntuitionBase->Micros) same++;
            Permit();
            s0 = im->Seconds; m0 = im->Micros;
            ReplyMsg((struct Message *)im);
            n++;
        }
    }
    for (k = 0; k < 16; k++)
        if (hist[k] > 2) { probe_s("ticks "); probe_dec(k); probe_s(" frames apart\n"); }
    probe_s("time stamps are IntuitionBase's: "); probe_dec(same >= n - 2); probe_ch('\n');
    CloseWindow(w);
    probe_flush();
    return 0;
}
