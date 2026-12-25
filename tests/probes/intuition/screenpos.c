/*
 * Probe: OpenScreen() with a LeftEdge/TopEdge far outside the display.
 * Fish 146 C-Light asks for a 384x480 HAM interlaced screen at -672,3932.
 * Prints where the screen is, and where MoveScreen() then takes it.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct Library *IntuitionBase;

static void one(WORD l, WORD t, WORD w, WORD h, WORD d, UWORD modes)
{
    struct NewScreen ns = { 0, 0, 0, 0, 0, 0, 1, 0, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    struct Screen *s;

    ns.LeftEdge = l; ns.TopEdge = t; ns.Width = w; ns.Height = h; ns.Depth = d; ns.ViewModes = modes;
    s = OpenScreen(&ns);
    probe_dec(w); probe_ch('x'); probe_dec(h); probe_ch(' '); probe_hex(modes, 4);
    probe_s(" at "); probe_dec(l); probe_ch(','); probe_dec(t); probe_s(" -> ");
    if (!s) { probe_s("no screen\n"); return; }
    probe_dec(s->LeftEdge); probe_ch(','); probe_dec(s->TopEdge);
    probe_s(" viewport "); probe_dec(s->ViewPort.DxOffset); probe_ch(','); probe_dec(s->ViewPort.DyOffset);
    MoveScreen(s, 1000, 0); probe_s(" | right "); probe_dec(s->LeftEdge);
    MoveScreen(s, -3000, 0); probe_s(" left "); probe_dec(s->LeftEdge);
    MoveScreen(s, 0, 3000); probe_s(" down "); probe_dec(s->TopEdge);
    MoveScreen(s, 0, -6000); probe_s(" up "); probe_dec(s->TopEdge);
    probe_ch('\n');
    CloseScreen(s);
}

int main(void)
{
    static const WORD size[][4] = { { 320, 200, 2, 0 }, { 640, 256, 2, (WORD)HIRES }, { 384, 480, 5, HAM | LACE },
                                    { 320, 512, 2, LACE }, { 320, 400, 2, 0 }, { 640, 200, 2, (WORD)HIRES }, { 800, 600, 2, (WORD)(HIRES | LACE) } };
    static const WORD pos[][2] = { { 0, 0 }, { 0, 100 }, { 0, 3932 }, { 0, -10 }, { 0, -3000 }, { -10, 0 }, { -672, 0 }, { 20, 0 }, { 900, 0 }, { -672, 3932 } };
    WORD i, k;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    if (!IntuitionBase)
        return 20;
    for (i = 0; i < 7; i++)
        for (k = 0; k < 10; k++)
            one(pos[k][0], pos[k][1], size[i][0], size[i][1], size[i][2], (UWORD)size[i][3]);
    probe_flush();
    return 0;
}
