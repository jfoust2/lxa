/*
 * Probe: what NewModifyProp() and ModifyProp() leave of PropInfo.Flags
 * (Fish 804 TrueED: a PROPNEWLOOK gadget stays one although
 * NewModifyProp() gets flags without it), and which look is drawn.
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

static void row(struct Window *w)
{
    WORD x;

    probe_ch(' ');
    for (x = 19; x < 32; x++)
        probe_ch('0' + (char)(ReadPixel(w->RPort, x, 34) & 3));
    probe_ch('\n');
}

static void run(struct Window *w, UWORD before, UWORD after)
{
    WORD i;

    for (i = 0; i < 2; i++) {
        SetAPen(w->RPort, 0);
        RectFill(w->RPort, 10, 15, 60, 70);
        memset(&knob, 0, sizeof(knob));
        memset(&g, 0, sizeof(g));
        memset(&pi, 0, sizeof(pi));
        pi.Flags = before; pi.VertBody = 0xffff; pi.HorizBody = 0xffff;
        g.LeftEdge = 20; g.TopEdge = 20; g.Width = 10; g.Height = 40; g.Flags = GFLG_GADGIMAGE;
        g.Activation = GACT_RELVERIFY; g.GadgetType = GTYP_PROPGADGET;
        g.GadgetRender = (APTR)&knob; g.SpecialInfo = (APTR)&pi;
        AddGList(w, &g, -1, 1, NULL);
        probe_hex(before, 4);
        probe_s(" added "); probe_hex(pi.Flags, 4);
        RefreshGList(&g, w, NULL, 1);
        probe_s(" drawn "); probe_hex(pi.Flags, 4);
        row(w);
        if (i)
            ModifyProp(&g, w, NULL, after, 0, 0, 0xffff, 0xffff);
        else
            NewModifyProp(&g, w, NULL, after, 0, 0, 0xffff, 0xffff, 1);
        probe_s(i ? "   ModifyProp " : "   NewModifyProp "); probe_hex(after, 4);
        probe_s(" -> "); probe_hex(pi.Flags, 4);
        Delay(2);
        row(w);
        RemoveGList(w, &g, 1);
    }
}

int main(void)
{
    struct Window *w;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 30, WA_Top, 20, WA_Width, 200, WA_Height, 100, WA_Flags, WFLG_ACTIVATE, TAG_END);
    if (!w)
        return 20;
    run(w, AUTOKNOB | FREEVERT, AUTOKNOB | FREEVERT);
    run(w, AUTOKNOB | FREEVERT | PROPNEWLOOK | PROPBORDERLESS, AUTOKNOB | FREEVERT | PROPBORDERLESS);
    run(w, AUTOKNOB | FREEVERT | PROPNEWLOOK, AUTOKNOB | FREEVERT);
    run(w, AUTOKNOB | FREEVERT, AUTOKNOB | FREEVERT | PROPNEWLOOK);
    run(w, AUTOKNOB | FREEVERT, AUTOKNOB | FREEVERT | PROPBORDERLESS);
    run(w, AUTOKNOB | FREEVERT | KNOBHIT, AUTOKNOB | FREEVERT);
    run(w, 0, 0xFFFF & ~KNOBHIT);
    CloseWindow(w);
    probe_flush();
    return 0;
}
