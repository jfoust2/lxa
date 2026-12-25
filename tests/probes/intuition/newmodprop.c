/*
 * Probe: what NewModifyProp() redraws of a proportional gadget: the gadget
 * is painted over with pen 3, then its values change (or not). Fish 668
 * Textra calls it with the values the gadget has already.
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

static struct Window *w;
static struct Image knob;
static BOOL custom;
static struct PropInfo pi;
static struct Gadget g;

static void rows(void)
{
    WORD x, y, n;
    char prev[60], cur[60];

    prev[0] = 0;
    for (y = 29, n = 1; y < 42; y++, n++) {
        for (x = 0; x < 44; x++)
            cur[x] = '0' + (char)(ReadPixel(w->RPort, 18 + x, y) & 3);
        cur[44] = 0;
        if (y == 41 || strcmp(prev, cur)) {
            if (prev[0]) { probe_s("    "); probe_s(prev); probe_s(" x"); probe_dec(n); probe_ch('\n'); }
            strcpy(prev, cur);
            n = 0;
        }
    }
}

static void run(const char *name, UWORD flags, UWORD pot, UWORD body, UWORD nflags, UWORD npot, UWORD nbody, WORD num)
{
    SetAPen(w->RPort, 0);
    RectFill(w->RPort, 10, 25, 100, 50);
    memset(&knob, 0, sizeof(knob));
    memset(&g, 0, sizeof(g));
    memset(&pi, 0, sizeof(pi));
    pi.Flags = flags; pi.HorizPot = pot; pi.HorizBody = body; pi.VertBody = 0xffff;
    if (custom) {   /* a solid 7x4 knob of the program's own */
        knob.Width = 7; knob.Height = 4; knob.PlaneOnOff = 2; knob.TopEdge = 1;
    }
    g.LeftEdge = 20; g.TopEdge = 30; g.Width = 40; g.Height = 10; g.Flags = GFLG_GADGIMAGE;
    g.Activation = GACT_RELVERIFY; g.GadgetType = GTYP_PROPGADGET;
    g.GadgetRender = (APTR)&knob; g.SpecialInfo = (APTR)&pi;
    AddGList(w, &g, -1, 1, NULL);
    RefreshGList(&g, w, NULL, 1);
    SetAPen(w->RPort, 3);
    RectFill(w->RPort, 18, 28, 64, 42);
    NewModifyProp(&g, w, NULL, nflags, npot, 0, nbody, 0xffff, num);
    Delay(3);
    probe_s("  "); probe_s(name); probe_s(": knob "); probe_dec(knob.LeftEdge); probe_ch(','); probe_dec(knob.TopEdge);
    probe_ch(' '); probe_dec(knob.Width); probe_ch('x'); probe_dec(knob.Height); probe_ch('\n');
    rows();
    RemoveGList(w, &g, 1);
}

int main(void)
{
    static const UWORD fl[] = { AUTOKNOB | FREEHORIZ, AUTOKNOB | FREEHORIZ | PROPNEWLOOK,
                                AUTOKNOB | FREEHORIZ | PROPBORDERLESS, AUTOKNOB | FREEHORIZ | PROPNEWLOOK | PROPBORDERLESS };
    static const char *nm[] = { "old look", "new look", "old look, borderless", "new look, borderless" };
    WORD i;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 30, WA_Top, 20, WA_Width, 200, WA_Height, 80, WA_Flags, WFLG_ACTIVATE, TAG_END);
    if (!w)
        return 20;
    for (i = 0; i < 4; i++) {
        UWORD f = fl[i];

        P_SECTION(nm[i]);
        run("same values", f, 0x4000, 0x4000, f, 0x4000, 0x4000, 1);
        run("same knob, other pot", f, 0x4000, 0x4000, f, 0x4001, 0x4000, 1);
        run("right by a little", f, 0x4000, 0x4000, f, 0x6000, 0x4000, 1);
        run("left by a little", f, 0x8000, 0x4000, f, 0x6000, 0x4000, 1);
        run("far to the right", f, 0x0000, 0x4000, f, 0xffff, 0x4000, 1);
        run("body grows", f, 0x4000, 0x4000, f, 0x4000, 0x6000, 1);
        run("body shrinks", f, 0x4000, 0x6000, f, 0x4000, 0x4000, 1);
        run("body and pot", f, 0x0000, 0x4000, f, 0x8000, 0x6000, 1);
        run("other border flag", f, 0x4000, 0x4000, f ^ PROPBORDERLESS, 0x4000, 0x4000, 1);
        run("full, other border flag", f, 0, 0xffff, f ^ PROPBORDERLESS, 0, 0xffff, 1);
        run("numGad 0", f, 0x4000, 0x4000, f, 0x8000, 0x4000, 0);
    }
    P_SECTION("other counts");
    run("numGad 2", fl[0], 0x4000, 0x4000, fl[0], 0x8000, 0x4000, 2);
    run("numGad -1", fl[0], 0x4000, 0x4000, fl[0], 0x8000, 0x4000, -1);
    run("numGad -1, same values", fl[0], 0x4000, 0x4000, fl[0], 0x4000, 0x4000, -1);
    custom = TRUE;
    P_SECTION("own knob image");
    for (i = 0; i < 2; i++) {
        run("same values", fl[i] & ~AUTOKNOB, 0x4000, 0x4000, fl[i] & ~AUTOKNOB, 0x4000, 0x4000, 1);
        run("to the right", fl[i] & ~AUTOKNOB, 0x4000, 0x4000, fl[i] & ~AUTOKNOB, 0x8000, 0x4000, 1);
        run("body only", fl[i] & ~AUTOKNOB, 0x4000, 0x4000, fl[i] & ~AUTOKNOB, 0x4000, 0x8000, 1);
    }
    CloseWindow(w);
    probe_flush();
    return 0;
}
