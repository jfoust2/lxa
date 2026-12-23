/*
 * Probe: an old-look AUTOKNOB proportional gadget whose knob fills the
 * container (InstantSlideShow 1.07's file list: 15x123, VertBody 0xffff),
 * with and without GFLG_GADGIMAGE, and narrower/lower ones.  Prints the
 * gadget's pixels after RefreshGList(), NewModifyProp() and ModifyProp() and the PropInfo layout fields Intuition filled in.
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

static void one(struct Window *w, WORD gw, WORD gh, UWORD flags, UWORD pflags, UWORD hbody, UWORD vbody)
{
    static struct Image knob;
    static struct PropInfo pi;
    static struct Gadget g;
    LONG x, y, n = 1, pass;
    static char prev[40], cur[40];

    pi.Flags = pflags; pi.HorizPot = 0; pi.VertPot = 0; pi.HorizBody = hbody; pi.VertBody = vbody;
    g.NextGadget = NULL; g.LeftEdge = 30; g.TopEdge = 20; g.Width = gw; g.Height = gh;
    g.Flags = flags; g.Activation = GACT_RELVERIFY | GACT_IMMEDIATE; g.GadgetType = GTYP_PROPGADGET;
    g.GadgetRender = (APTR)&knob; g.SpecialInfo = (APTR)&pi;
    SetAPen(w->RPort, 2);
    RectFill(w->RPort, 20, 15, 100, 55);
    AddGList(w, &g, -1, 1, NULL);
    RefreshGList(&g, w, NULL, 1);
    for (pass = 0; pass < 3; pass++)
    {
    if (pass == 1)
    {
        /* from a small knob at the bottom to the wanted one */
        NewModifyProp(&g, w, NULL, pflags, 0xffff, 0xffff, 0x1000, 0x1000, 1);
        NewModifyProp(&g, w, NULL, pflags, 0, 0, hbody, vbody, 1);
        probe_s("  after NewModifyProp\n");
    }
    if (pass == 2)
    {
        ModifyProp(&g, w, NULL, pflags, 0xffff, 0xffff, 0x1000, 0x1000);
        ModifyProp(&g, w, NULL, pflags, 0, 0, hbody, vbody);
        probe_s("  after ModifyProp\n");
    }
    probe_s("  "); probe_dec(gw); probe_ch('x'); probe_dec(gh);
    probe_s(" flags "); probe_hex(flags, 4); probe_s(" prop "); probe_hex(pflags, 4);
    probe_s(" body "); probe_hex(hbody, 4); probe_ch('/'); probe_hex(vbody, 4);
    probe_s(": container "); probe_dec(pi.CWidth); probe_ch('x'); probe_dec(pi.CHeight);
    probe_s(" border "); probe_dec(pi.LeftBorder); probe_ch(','); probe_dec(pi.TopBorder);
    probe_s(" knob "); probe_dec(knob.LeftEdge); probe_ch(','); probe_dec(knob.TopEdge); probe_ch(' ');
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
    P_SECTION("old-look AUTOKNOB proportional gadgets");
    if ((s = OpenScreen(&ns)))
    {
        nw.Screen = s;
        if ((w = OpenWindow(&nw)))
        {
            one(w, 15, 123, GFLG_GADGIMAGE, AUTOKNOB | FREEVERT, 0, 0xffff);
            one(w, 15, 123, 0, AUTOKNOB | FREEVERT, 0, 0xffff);
            one(w, 15, 123, GFLG_GADGIMAGE, AUTOKNOB | FREEVERT, 0, 0x4000);
            one(w, 15, 30, GFLG_GADGIMAGE, AUTOKNOB | FREEVERT, 0xffff, 0xffff);
            one(w, 16, 30, 0, AUTOKNOB | FREEVERT, 0, 0x8000);
            one(w, 38, 9, GFLG_GADGIMAGE, AUTOKNOB | FREEHORIZ, 0xffff, 0);
            one(w, 38, 9, 0, AUTOKNOB | FREEHORIZ, 0x4000, 0xffff);
            one(w, 30, 20, 0, AUTOKNOB | FREEHORIZ | FREEVERT, 0x8000, 0x8000);
            one(w, 15, 30, 0, AUTOKNOB | FREEVERT | PROPBORDERLESS, 0, 0xffff);
            CloseWindow(w);
        }
        CloseScreen(s);
    }
    probe_flush();
    return 0;
}
