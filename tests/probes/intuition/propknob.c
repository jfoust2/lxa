/*
 * Probe: a proportional gadget with the program's own knob image (no
 * AUTOKNOB).  ConcertCraft's volume sliders are 16x26 FREEVERT gadgets
 * with an 8x3 knob image.  Printed: where Intuition puts the knob (it
 * writes the position into the Image's LeftEdge/TopEdge) and the pixels.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <string.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static void one(struct Window *w, WORD gw, WORD gh, WORD kw, WORD kh, UWORD pflags,
                UWORD hpot, UWORD vpot, UWORD hbody, UWORD vbody)
{
    static struct Image knob;
    static struct PropInfo pi;
    static struct Gadget g;
    static char prev[40], cur[40];
    LONG x, y, n = 1;

    memset(&knob, 0, sizeof(knob));
    knob.LeftEdge = 3; knob.TopEdge = 5;        /* Intuition overwrites these */
    knob.Width = kw; knob.Height = kh; knob.Depth = 0; knob.PlanePick = 0; knob.PlaneOnOff = 3;
    pi.Flags = pflags; pi.HorizPot = hpot; pi.VertPot = vpot; pi.HorizBody = hbody; pi.VertBody = vbody;
    g.NextGadget = NULL; g.LeftEdge = 30; g.TopEdge = 20; g.Width = gw; g.Height = gh;
    g.Flags = GFLG_GADGIMAGE; g.Activation = GACT_RELVERIFY; g.GadgetType = GTYP_PROPGADGET;
    g.GadgetRender = (APTR)&knob; g.SpecialInfo = (APTR)&pi;
    SetAPen(w->RPort, 2);
    RectFill(w->RPort, 20, 15, 100, 60);
    AddGList(w, &g, -1, 1, NULL);
    RefreshGList(&g, w, NULL, 1);
    probe_s("  "); probe_dec(gw); probe_ch('x'); probe_dec(gh); probe_s(" knob "); probe_dec(kw); probe_ch('x'); probe_dec(kh);
    probe_s(" prop "); probe_hex(pflags, 4);
    probe_s(" pot "); probe_hex(hpot, 4); probe_ch('/'); probe_hex(vpot, 4);
    probe_s(" body "); probe_hex(hbody, 4); probe_ch('/'); probe_hex(vbody, 4);
    probe_s(": container "); probe_dec(pi.CWidth); probe_ch('x'); probe_dec(pi.CHeight);
    probe_s(" border "); probe_dec(pi.LeftBorder); probe_ch(','); probe_dec(pi.TopBorder);
    probe_s(" image "); probe_dec(knob.LeftEdge); probe_ch(','); probe_dec(knob.TopEdge); probe_ch(' ');
    probe_dec(knob.Width); probe_ch('x'); probe_dec(knob.Height); probe_ch('\n');
    prev[0] = 0;
    for (y = 20; y <= 20 + gh; y++)
    {
        for (x = 0; x < gw && x < 39; x++)
            cur[x] = y < 20 + gh ? "0123456789abcdef"[ReadPixel(w->RPort, 30 + x, y) & 15] : 0;
        cur[x] = 0;
        if (prev[0] && !strcmp(prev, cur)) { n++; continue; }
        if (prev[0]) { probe_s("    "); probe_s(prev); probe_s(" x"); probe_dec(n); probe_ch('\n'); }
        strcpy(prev, cur); n = 1;
    }
    RemoveGList(w, &g, 1);
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    static struct NewWindow nw = { 0, 12, 300, 180, 0, 1, 0, WFLG_SMART_REFRESH | WFLG_ACTIVATE | WFLG_BORDERLESS,
                                   NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
    struct Screen *s;
    struct Window *w;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    P_SECTION("proportional gadgets with a custom knob image");
    if ((s = OpenScreen(&ns)))
    {
        nw.Screen = s;
        if ((w = OpenWindow(&nw)))
        {
            one(w, 16, 26, 8, 3, FREEVERT, 0, 0x7fff, 0, 0x1fff);
            one(w, 16, 26, 8, 3, FREEVERT, 0, 0, 0, 0x1fff);
            one(w, 16, 26, 8, 3, FREEVERT, 0, 0xffff, 0, 0x1fff);
            one(w, 16, 26, 8, 3, FREEVERT, 0x8000, 0x4000, 0xffff, 0xffff);
            one(w, 16, 26, 4, 3, FREEVERT, 0x8000, 0x4000, 0, 0);
            one(w, 38, 12, 6, 5, FREEHORIZ, 0x8000, 0x8000, 0x1000, 0);
            one(w, 38, 12, 6, 5, FREEHORIZ | FREEVERT, 0xffff, 0xffff, 0x1000, 0x1000);
            one(w, 38, 12, 6, 5, FREEHORIZ | PROPBORDERLESS, 0xffff, 0, 0x1000, 0);
            one(w, 16, 26, 20, 30, FREEVERT, 0, 0x8000, 0, 0x1000);
            CloseWindow(w);
        }
        CloseScreen(s);
    }
    probe_flush();
    return 0;
}
