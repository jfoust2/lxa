/*
 * Probe: how Intuition ghosts a disabled gadget that is not a GadTools
 * gadget.  3-D Professional 1.50 keeps disabled prop gadgets around its
 * drawing area; lxa overlaid a 50% checker in pen 1, 3.1 a sparse dot
 * pattern.  Prints the pixels of a disabled boolean (border), boolean
 * (image) and proportional gadget, and of OffGadget()/OnGadget(), for two
 * window positions (pattern phase), on an old-look custom screen whose
 * pens differ from the window's, and on the Workbench screen.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static void dump(const char *what, struct Window *w, struct Gadget *g)
{
    LONG x, y;

    probe_s("  "); probe_s(what); probe_ch('\n');
    for (y = g->TopEdge - 1; y <= g->TopEdge + g->Height; y++)
    {
        probe_s("   ");
        x = g->LeftEdge - 1;
        while (x <= g->LeftEdge + g->Width)
        {
            LONG p = ReadPixel(w->RPort, x, y), j = x;
            while (j <= g->LeftEdge + g->Width && ReadPixel(w->RPort, j, y) == p) j++;
            probe_ch(' '); probe_dec(p);
            if (j - x > 1) { probe_ch('*'); probe_dec(j - x); }
            x = j;
        }
        probe_ch('\n');
    }
}

static void run(struct Screen *s, UWORD type, WORD left, WORD top)
{
    static WORD xy[] = { 0, 0, 11, 0, 11, 5, 0, 5, 0, 0 };
    static struct Border bd = { 0, 0, 1, 0, JAM1, 5, xy, NULL };
    static struct Image im = { 0, 0, 12, 6, 2, NULL, 0, 2, NULL };
    static struct Image knob;
    static struct PropInfo pi = { AUTOKNOB | FREEVERT, 0, 0x4000, 0xffff, 0x8000 };
    static struct Gadget gb, gi, gp, go;
    static struct NewWindow nw = { 0, 0, 200, 60, 0, 1, 0,
                                   WFLG_DRAGBAR | WFLG_SMART_REFRESH | WFLG_ACTIVATE,
                                   NULL, NULL, (UBYTE *)"ghost", NULL, NULL, 0, 0, 0, 0, 0 };
    struct Window *w;

    gb.NextGadget = &gi; gb.LeftEdge = 21; gb.TopEdge = 21; gb.Width = 12; gb.Height = 6;
    gb.Flags = GFLG_GADGHCOMP | GFLG_DISABLED; gb.Activation = GACT_RELVERIFY;
    gb.GadgetType = GTYP_BOOLGADGET; gb.GadgetRender = (APTR)&bd; gb.GadgetID = 1;
    gi = gb; gi.NextGadget = &gp; gi.LeftEdge = 50; gi.Flags |= GFLG_GADGIMAGE; gi.GadgetRender = (APTR)&im; gi.GadgetID = 2;
    gp = gb; gp.NextGadget = &go; gp.LeftEdge = 80; gp.Width = 14; gp.Height = 16; gp.GadgetType = GTYP_PROPGADGET;
    gp.GadgetRender = (APTR)&knob; gp.SpecialInfo = (APTR)&pi; gp.GadgetID = 3;
    go = gb; go.NextGadget = NULL; go.LeftEdge = 120; go.Flags &= ~GFLG_DISABLED; go.GadgetID = 4;

    nw.Screen = s; nw.Type = type; nw.LeftEdge = left; nw.TopEdge = top;
    if (s) { nw.DetailPen = 4; nw.BlockPen = 6; } else { nw.DetailPen = 0; nw.BlockPen = 1; }
    if (!(w = OpenWindow(&nw)))
    {
        probe_s("  no window\n");
        return;
    }
    probe_s(" window at "); probe_dec(left); probe_ch(','); probe_dec(top); probe_ch('\n');
    SetAPen(w->RPort, 3);
    RectFill(w->RPort, w->BorderLeft, w->BorderTop, w->Width - w->BorderRight - 1, w->Height - w->BorderBottom - 1);
    AddGList(w, &gb, -1, 4, NULL);
    RefreshGList(&gb, w, NULL, 4);
    dump("disabled boolean, border", w, &gb);
    dump("disabled boolean, image", w, &gi);
    dump("disabled proportional", w, &gp);
    dump("enabled boolean", w, &go);
    OffGadget(&go, w, NULL);
    dump("OffGadget", w, &go);
    OffGadget(&go, w, NULL);
    dump("OffGadget again", w, &go);
    OnGadget(&go, w, NULL);
    dump("OnGadget", w, &go);
    OnGadget(&gb, w, NULL);
    dump("OnGadget of the border gadget", w, &gb);
    RemoveGList(w, &gb, 4);
    CloseWindow(w);
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 3, 2, 5, HIRES, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    struct Screen *s;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    P_SECTION("old-look custom screen, pens 2/5, window pens 4/6");
    if ((s = OpenScreen(&ns)))
    {
        run(s, CUSTOMSCREEN, 10, 20);
        run(s, CUSTOMSCREEN, 11, 21);
        CloseScreen(s);
    }
    P_SECTION("Workbench screen");
    run(NULL, WBENCHSCREEN, 10, 20);
    run(NULL, WBENCHSCREEN, 12, 21);
    probe_flush();
    return 0;
}
