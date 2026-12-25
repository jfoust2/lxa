/*
 * Probe: the knob of a PROPNEWLOOK gadget by its axes (none, vertical,
 * horizontal, both), in the window and in its right border, active and
 * inactive. Fish 668 Textra opens its window with scroll bars that have
 * neither FREEVERT nor FREEHORIZ yet.
 */
#include <intuition/intuition.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct Image knob;
static struct PropInfo pi;
static struct Gadget g;

static void rows(struct Window *w, const char *what, WORD x0)
{
    WORD x, y, n = 0;
    char prev[24], cur[24];

    Delay(4);
    probe_s("  "); probe_s(what); probe_s(" knob ");
    probe_dec(knob.LeftEdge); probe_ch(','); probe_dec(knob.TopEdge); probe_ch(' ');
    probe_dec(knob.Width); probe_ch('x'); probe_dec(knob.Height); probe_ch('\n');
    prev[0] = 0;
    for (y = 19; y < 42; y++, n++) {
        for (x = 0; x < 20; x++)
            cur[x] = '0' + (char)(ReadPixel(w->RPort, x0 + x, y) & 3);
        cur[20] = 0;
        if (y == 41 || strcmp(prev, cur)) {
            if (prev[0]) { probe_s("    "); probe_s(prev); probe_s(" x"); probe_dec(n); probe_ch('\n'); }
            strcpy(prev, cur);
            n = 0;
        }
    }
}

static void run(UWORD flags, UWORD body, BOOL border)
{
    struct Window *w, *o;
    WORD x0;

    memset(&knob, 0, sizeof(knob));
    memset(&g, 0, sizeof(g));
    memset(&pi, 0, sizeof(pi));
    pi.Flags = flags; pi.HorizPot = pi.VertPot = 0x8000; pi.HorizBody = pi.VertBody = body;
    g.LeftEdge = border ? -15 : 20; g.TopEdge = 20; g.Width = 16; g.Height = 20;
    g.Flags = GFLG_GADGIMAGE | (border ? GFLG_RELRIGHT : 0);
    g.Activation = GACT_RELVERIFY | (border ? GACT_RIGHTBORDER : 0); g.GadgetType = GTYP_PROPGADGET;
    g.GadgetRender = (APTR)&knob; g.SpecialInfo = (APTR)&pi;
    o = OpenWindowTags(NULL, WA_Left, 300, WA_Top, 20, WA_Width, 60, WA_Height, 30, TAG_END);
    w = OpenWindowTags(NULL, WA_Left, 30, WA_Top, 20, WA_Width, 100, WA_Height, 60, WA_Gadgets, (ULONG)&g,
                       WA_Flags, WFLG_ACTIVATE | WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET, TAG_END);
    if (!w || !o)
        return;
    x0 = border ? w->Width - 20 : 18;
    probe_s(border ? "border, flags " : "inside, flags "); probe_hex(flags, 4);
    probe_s(" body "); probe_hex(body, 4); probe_ch('\n');
    rows(w, "active", x0);
    if (border) {
        ActivateWindow(o);
        rows(w, "inactive", x0);
    }
    NewModifyProp(&g, w, NULL, flags | FREEVERT, 0x8000, 0x8000, body, body, 1);
    rows(w, "FREEVERT set, same knob", x0);
    CloseWindow(w);
    CloseWindow(o);
}

int main(void)
{
    static const UWORD axes[] = { 0, FREEVERT, FREEHORIZ, FREEVERT | FREEHORIZ };
    WORD i, j;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    for (j = 0; j < 2; j++) {
        P_SECTION(j ? "borderless" : "bordered");
        for (i = 0; i < 4; i++) {
            UWORD f = AUTOKNOB | PROPNEWLOOK | axes[i] | (j ? PROPBORDERLESS : 0);

            run(f, 0xffff, FALSE);
            run(f, 0x8000, FALSE);
            run(f, 0xffff, TRUE);
            run(f, 0x8000, TRUE);
        }
    }
    P_SECTION("old look, no axis");
    run(AUTOKNOB, 0xffff, FALSE);
    run(AUTOKNOB, 0x8000, FALSE);
    run(AUTOKNOB, 0xffff, TRUE);
    probe_flush();
    return 0;
}
