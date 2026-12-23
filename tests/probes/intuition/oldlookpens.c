/*
 * Probe: which pens Intuition draws an old-look screen's windows with.
 * A custom screen opened by OpenScreen() without SA_Pens, with several
 * combinations of screen and window DetailPen/BlockPen.  For each: the
 * DrawInfo pens, the active and the inactive window's top border and left
 * border, a GACT_TOPBORDER image gadget in the title bar under a title of
 * spaces, and AUTOKNOB prop gadgets, old and PROPNEWLOOK (Photon Paint's
 * tool box, DiskMaster's scroll bars); then a window lower than its title
 * bar.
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

static void row(struct RastPort *rp, LONG x0, LONG y, LONG w)
{
    LONG i = 0;
    probe_s("   y"); probe_dec(y); probe_ch(':');
    while (i < w)
    {
        LONG p = ReadPixel(rp, x0 + i, y), j = i;
        while (j < w && ReadPixel(rp, x0 + j, y) == p) j++;
        probe_ch(' '); probe_dec(p); probe_ch('*'); probe_dec(j - i);
        i = j;
    }
    probe_ch('\n');
}

static void frame(const char *what, struct Window *w)
{
    probe_s("  "); probe_s(what); probe_s(" bt "); probe_dec(w->BorderTop); probe_ch('\n');
    row(w->RPort, 0, 0, w->Width);
    row(w->RPort, 0, 1, w->Width);
    row(w->RPort, 0, 5, w->Width);
    row(w->RPort, 0, w->BorderTop - 1, w->Width);
    row(w->RPort, 0, w->BorderTop + 2, w->Width);
    row(w->RPort, 0, w->Height - 1, w->Width);
}

static void combo(LONG sd, LONG sb, LONG wd, LONG wb)
{
    static struct NewScreen ns = { 0, 0, 320, 200, 4, 0, 1, 0, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    static struct Image im = { 0, 0, 10, 6, 4, NULL, 0, 9, NULL };
    static struct Image knob, knob2;
    static struct PropInfo pi, pi2;
    static struct Gadget gimg, gprop, gprop2;
    static struct NewWindow nw = { 10, 20, 120, 60, 0, 1, 0,
                                   WFLG_DRAGBAR | WFLG_CLOSEGADGET | WFLG_ACTIVATE | WFLG_SIMPLE_REFRESH,
                                   NULL, NULL, (UBYTE *)"            ", NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
    struct Screen *s; struct Window *a, *b; struct DrawInfo *dri; LONG i;

    probe_s("-- screen pens "); probe_dec(sd); probe_ch(','); probe_dec(sb);
    probe_s(" window pens "); probe_dec(wd); probe_ch(','); probe_dec(wb); probe_ch('\n');
    ns.DetailPen = (UBYTE)sd; ns.BlockPen = (UBYTE)sb;
    if (!(s = OpenScreen(&ns))) { probe_s("  no screen\n"); return; }
    if ((dri = GetScreenDrawInfo(s)))
    {
        probe_s("  dri flags "); probe_dec(dri->dri_Flags); probe_s(" pens");
        for (i = 0; i < dri->dri_NumPens; i++) { probe_ch(' '); probe_dec(dri->dri_Pens[i]); }
        probe_ch('\n');
        FreeScreenDrawInfo(s, dri);
    }
    gimg.NextGadget = &gprop; gimg.LeftEdge = 60; gimg.TopEdge = 2; gimg.Width = 10; gimg.Height = 6;
    gimg.Flags = GFLG_GADGIMAGE | GFLG_GADGHCOMP; gimg.Activation = GACT_TOPBORDER | GACT_RELVERIFY;
    gimg.GadgetType = GTYP_BOOLGADGET; gimg.GadgetRender = (APTR)&im; gimg.GadgetID = 1;
    gprop.NextGadget = &gprop2; gprop.LeftEdge = 10; gprop.TopEdge = 20; gprop.Width = 60; gprop.Height = 12;
    gprop.Flags = GFLG_GADGHNONE; gprop.Activation = GACT_RELVERIFY; gprop.GadgetType = GTYP_PROPGADGET;
    gprop.GadgetRender = (APTR)&knob; gprop.SpecialInfo = (APTR)&pi; gprop.GadgetID = 2;
    pi.Flags = AUTOKNOB | FREEHORIZ; pi.HorizPot = 0; pi.HorizBody = 0x4000; pi.VertBody = 0xffff;
    gprop2 = gprop; gprop2.NextGadget = NULL; gprop2.TopEdge = 36; gprop2.GadgetRender = (APTR)&knob2;
    gprop2.SpecialInfo = (APTR)&pi2; gprop2.GadgetID = 3; pi2 = pi; pi2.Flags |= PROPNEWLOOK;
    nw.Screen = s; nw.DetailPen = (UBYTE)wd; nw.BlockPen = (UBYTE)wb; nw.FirstGadget = &gimg; nw.LeftEdge = 10;
    if ((a = OpenWindow(&nw)))
    {
        Delay(10);
        frame("active", a);
        probe_s("  prop\n");
        for (i = 0; i < 4; i++) row(a->RPort, 10, 20 + i, 60);
        row(a->RPort, 10, 31, 60);
        probe_s("  prop newlook\n");
        for (i = 0; i < 4; i++) row(a->RPort, 10, 36 + i, 60);
        row(a->RPort, 10, 47, 60);
        nw.FirstGadget = NULL; nw.LeftEdge = 150;
        if ((b = OpenWindow(&nw)))
        {
            Delay(10);
            frame("inactive", a);
            CloseWindow(b);
        }
        CloseWindow(a);
    }
    CloseScreen(s);
}

/* a window lower than its title bar, with only a close gadget (DiskMaster) */
static void low(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 3, 3, 2, HIRES, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    static struct NewWindow nw = { 0, 0, 27, 10, 0, 1, 0, WFLG_CLOSEGADGET | WFLG_RMBTRAP | WFLG_NOCAREREFRESH,
                                   NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
    struct Screen *s; struct Window *a, *b; LONG y;

    probe_s("-- low window 27x10\n");
    if (!(s = OpenScreen(&ns))) return;
    nw.Screen = s; nw.LeftEdge = 0; nw.Width = 27; nw.Height = 10; nw.Flags |= WFLG_ACTIVATE;
    if ((a = OpenWindow(&nw)))
    {
        Delay(10);
        probe_s("  active bt "); probe_dec(a->BorderTop); probe_ch('\n');
        for (y = 0; y < 10; y++) row(a->RPort, 0, y, 27);
        nw.LeftEdge = 100; nw.Width = 100; nw.Height = 50;
        if ((b = OpenWindow(&nw)))
        {
            Delay(10);
            probe_s("  inactive\n");
            for (y = 0; y < 10; y++) row(a->RPort, 0, y, 27);
            CloseWindow(b);
        }
        CloseWindow(a);
    }
    CloseScreen(s);
}

int main(void)
{
    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    combo(0, 1, 0, 1);
    combo(0, 1, 255, 255);
    combo(3, 2, 3, 2);
    combo(3, 2, 255, 255);
    combo(12, 12, 6, 12);
    combo(2, 3, 5, 6);
    combo(1, 0, 1, 0);
    combo(5, 5, 5, 5);
    low();
    probe_flush();
    return 0;
}
