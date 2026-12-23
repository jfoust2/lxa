/*
 * Probe: what SetWindowTitles() and ActivateWindow() do to a program's
 * GACT_TOPBORDER image gadget in the title bar (Photon Paint's tool box
 * keeps a "SCREEN" label and two arrows there and sets a title of spaces).
 * Row 5 of the title bar is printed after each step, on an old-look custom
 * screen and on the Workbench screen.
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

static void row(const char *what, struct Window *w)
{
    LONG i = 0;
    probe_s("  "); probe_s(what); probe_s(" active "); probe_dec((w->Flags & WFLG_WINDOWACTIVE) != 0); probe_ch(':');
    while (i < w->Width)
    {
        LONG p = ReadPixel(w->RPort, i, 5), j = i;
        while (j < w->Width && ReadPixel(w->RPort, j, 5) == p) j++;
        probe_ch(' '); probe_dec(p); probe_ch('*'); probe_dec(j - i);
        i = j;
    }
    probe_ch('\n');
}

static void run(struct Screen *s, UWORD type)
{
    static struct Image im = { 0, 0, 10, 6, 2, NULL, 0, 2, NULL };
    static struct Gadget gimg, gnarrow;
    static struct NewWindow nw = { 10, 20, 160, 60, 0, 1, 0,
                                   WFLG_DRAGBAR | WFLG_CLOSEGADGET | WFLG_SIMPLE_REFRESH,
                                   NULL, NULL, (UBYTE *)"", NULL, NULL, 0, 0, 0, 0, 0 };
    struct Window *a, *b;

    gimg.LeftEdge = 40; gimg.TopEdge = 2; gimg.Width = 10; gimg.Height = 6;
    gimg.Flags = GFLG_GADGIMAGE | GFLG_GADGHCOMP; gimg.Activation = GACT_TOPBORDER | GACT_RELVERIFY;
    gimg.GadgetType = GTYP_BOOLGADGET; gimg.GadgetRender = (APTR)&im; gimg.GadgetID = 1;
    /* a second one whose select box is 2 pixels wide: its image is wider */
    gimg.NextGadget = NULL; gnarrow = gimg; gnarrow.LeftEdge = 70; gnarrow.Width = 2; gnarrow.GadgetID = 2; gimg.NextGadget = &gnarrow;
    nw.Screen = s; nw.Type = type;
    nw.FirstGadget = NULL; nw.LeftEdge = 180; nw.Flags |= WFLG_ACTIVATE;
    b = OpenWindow(&nw);
    Delay(10);
    nw.FirstGadget = &gimg; nw.LeftEdge = 10; nw.Flags &= ~WFLG_ACTIVATE;
    if ((a = OpenWindow(&nw)))
    {
        Delay(10);
        row("opened", a);
        SetWindowTitles(a, (UBYTE *)"            ", (UBYTE *)-1);
        row("title of spaces", a);
        SetWindowTitles(a, (UBYTE *)"MMMMMMMMMMMM", (UBYTE *)-1);
        row("title of Ms", a);
        RefreshGList(&gimg, a, NULL, 2);
        row("RefreshGList", a);
        SetWindowTitles(a, (UBYTE *)"            ", (UBYTE *)-1);
        row("title of spaces", a);
        RefreshGList(&gimg, a, NULL, 2);
        ActivateWindow(a);
        row("ActivateWindow", a);
        SetWindowTitles(a, (UBYTE *)"            ", (UBYTE *)-1);
        row("title of spaces", a);
        Delay(10);
        row("after Delay", a);
        SetWindowTitles(a, (UBYTE *)"            ", (UBYTE *)-1);
        row("title of spaces", a);
        SetWindowTitles(a, (UBYTE *)"MM", (UBYTE *)-1);
        row("title MM", a);
        CloseWindow(a);
    }
    if (b) CloseWindow(b);
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    struct Screen *s;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    P_SECTION("old-look custom screen");
    if ((s = OpenScreen(&ns)))
    {
        run(s, CUSTOMSCREEN);
        CloseScreen(s);
    }
    P_SECTION("Workbench screen");
    run(NULL, WBENCHSCREEN);
    probe_flush();
    return 0;
}
