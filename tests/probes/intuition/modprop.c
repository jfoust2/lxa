/*
 * Probe: what ModifyProp() redraws.  Aegis Draw sets its two scroll bars
 * with ModifyProp() right after OpenWindow() and never refreshes them
 * itself.  Three AUTOKNOB proportional gadgets A, B, C (in list order) are
 * painted over with pen 2, the PropInfo of each is changed behind
 * Intuition's back, then ModifyProp() is called for B.  Printed: which
 * gadgets were drawn again and the knob Intuition laid out for each.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include <string.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct Image knob[3];
static struct PropInfo pi[3];
static struct Gadget g[3];

static void show(struct Window *w, const char *what)
{
    LONG i, x, y, n;

    probe_s(what); probe_ch('\n');
    for (i = 0; i < 3; i++)
    {
        /* pixels of the gadget box that are no longer pen 2 */
        n = 0;
        for (y = 0; y < g[i].Height; y++)
            for (x = 0; x < g[i].Width; x++)
                if (ReadPixel(w->RPort, g[i].LeftEdge + x, g[i].TopEdge + y) != 2)
                    n++;
        probe_s("  "); probe_ch('A' + i); probe_s(n ? ": drawn" : ": not drawn");
        probe_s(", knob "); probe_dec(knob[i].LeftEdge); probe_ch(','); probe_dec(knob[i].TopEdge); probe_ch(' ');
        probe_dec(knob[i].Width); probe_ch('x'); probe_dec(knob[i].Height);
        probe_s(" pot "); probe_hex(pi[i].HorizPot, 4); probe_ch('/'); probe_hex(pi[i].VertPot, 4);
        probe_s(" body "); probe_hex(pi[i].HorizBody, 4); probe_ch('/'); probe_hex(pi[i].VertBody, 4);
        probe_ch('\n');
    }
}

static void smear(struct Window *w)
{
    LONG i;

    SetAPen(w->RPort, 2);
    SetDrMd(w->RPort, JAM1);
    RectFill(w->RPort, 10, 10, 250, 120);
    for (i = 0; i < 3; i++)
    {
        pi[i].VertPot = 0xffff;
        pi[i].VertBody = 0x2000;
    }
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    static struct NewWindow nw = { 0, 12, 300, 180, 0, 1, 0, WFLG_SMART_REFRESH | WFLG_ACTIVATE | WFLG_BORDERLESS,
                                   NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
    struct Screen *s;
    struct Window *w;
    LONG i;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    P_SECTION("ModifyProp(): what is drawn again");
    for (i = 0; i < 3; i++)
    {
        pi[i].Flags = AUTOKNOB | FREEVERT; pi[i].VertBody = 0x8000;
        g[i].NextGadget = i < 2 ? &g[i + 1] : NULL;
        g[i].LeftEdge = 20 + 40 * i; g[i].TopEdge = 20; g[i].Width = 16; g[i].Height = 80;
        g[i].Flags = GFLG_GADGIMAGE; g[i].Activation = GACT_RELVERIFY; g[i].GadgetType = GTYP_PROPGADGET;
        g[i].GadgetRender = (APTR)&knob[i]; g[i].SpecialInfo = (APTR)&pi[i];
    }
    if ((s = OpenScreen(&ns)))
    {
        nw.Screen = s;
        if ((w = OpenWindow(&nw)))
        {
            AddGList(w, &g[0], -1, 3, NULL);
            RefreshGList(&g[0], w, NULL, 3);
            smear(w);
            show(w, "painted over, PropInfo changed by hand");
            ModifyProp(&g[1], w, NULL, AUTOKNOB | FREEVERT, 0, 0x8000, 0, 0x4000);
            show(w, "after ModifyProp(B)");
            smear(w);
            NewModifyProp(&g[1], w, NULL, AUTOKNOB | FREEVERT, 0, 0x4000, 0, 0x4000, 1);
            show(w, "after NewModifyProp(B, 1)");
            smear(w);
            NewModifyProp(&g[0], w, NULL, AUTOKNOB | FREEVERT, 0, 0x4000, 0, 0x4000, 2);
            show(w, "after NewModifyProp(A, 2)");
            smear(w);
            NewModifyProp(&g[0], w, NULL, AUTOKNOB | FREEVERT, 0, 0x4000, 0, 0x4000, -1);
            show(w, "after NewModifyProp(A, -1)");
            smear(w);
            /* a gadget that is not in the window's list */
            RemoveGList(w, &g[2], 1);
            ModifyProp(&g[2], w, NULL, AUTOKNOB | FREEVERT, 0, 0x8000, 0, 0x4000);
            show(w, "after ModifyProp(C), C removed from the window");
            RemoveGList(w, &g[0], 2);
            CloseWindow(w);
        }
        CloseScreen(s);
    }
    probe_flush();
    return 0;
}
