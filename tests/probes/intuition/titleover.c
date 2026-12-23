/*
 * Probe: a program's own gadgets on top of the title bar's system gadgets.
 * Sculpt-Animate 4D puts two 16x9 image gadgets at 0,0 and 16,0 of windows
 * that also have a close gadget, and its windows have the size gadget's
 * zoom gadget next to the depth gadget.  Prints the title bar rows (one
 * character per pixel) of such a window on an old-look custom screen and
 * on the Workbench screen: after opening, while inactive, active again,
 * and after RefreshWindowFrame().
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

static void bar(const char *what, struct Window *w)
{
    LONG x, y;

    probe_s("  "); probe_s(what); probe_s(", active "); probe_dec((w->Flags & WFLG_WINDOWACTIVE) != 0); probe_ch('\n');
    for (y = 0; y < w->BorderTop; y++)
    {
        probe_s("   ");
        for (x = 0; x < w->Width; x++)
        {
            if (x == 44) { probe_s(" ~ "); x = w->Width - 52; }
            probe_ch("0123456789abcdef"[ReadPixel(w->RPort, x, y) & 15]);
        }
        probe_ch('\n');
    }
}

static void run(struct Screen *s, UWORD type, BOOL topborder)
{
    static const UWORD data[] = { 0xffff, 0x8001, 0xbffd, 0xa005, 0xa005, 0xbffd, 0x8001, 0x8001, 0xffff };
    static struct Image im = { 0, 0, 16, 9, 1, NULL, 1, 0, NULL };
    static struct Gadget g1, g2;
    static struct NewWindow nw = { 10, 20, 200, 60, 0, 1, 0,
                                   WFLG_DRAGBAR | WFLG_CLOSEGADGET | WFLG_DEPTHGADGET | WFLG_SIZEGADGET |
                                   WFLG_SMART_REFRESH | WFLG_ACTIVATE,
                                   NULL, NULL, (UBYTE *)" T", NULL, NULL, 40, 30, 300, 100, 0 };
    struct Window *a, *b;
    UWORD *chip = AllocMem(sizeof(data), MEMF_CHIP);

    if (!chip)
        return;
    CopyMem((APTR)data, chip, sizeof(data));
    im.ImageData = chip;
    g1.NextGadget = &g2; g1.LeftEdge = 0; g1.TopEdge = 0; g1.Width = 16; g1.Height = 9;
    g1.Flags = GFLG_GADGIMAGE | GFLG_GADGHCOMP; g1.Activation = GACT_RELVERIFY | GACT_IMMEDIATE | (topborder ? GACT_TOPBORDER : 0);
    g1.GadgetType = GTYP_BOOLGADGET; g1.GadgetRender = (APTR)&im; g1.GadgetID = 11;
    g2 = g1; g2.NextGadget = NULL; g2.LeftEdge = 16; g2.GadgetID = 12;
    nw.Screen = s; nw.Type = type; nw.FirstGadget = &g1; nw.LeftEdge = 10;
    probe_s(topborder ? " gadgets with GACT_TOPBORDER\n" : " gadgets without GACT_TOPBORDER\n");
    if (!(a = OpenWindow(&nw)))
    {
        FreeMem(chip, sizeof(data));
        return;
    }
    Delay(10);
    bar("opened", a);
    nw.FirstGadget = NULL; nw.LeftEdge = 300;
    b = OpenWindow(&nw);
    Delay(10);
    bar("another window opened", a);
    ActivateWindow(a);
    Delay(10);
    bar("ActivateWindow", a);
    RefreshWindowFrame(a);
    bar("RefreshWindowFrame", a);
    RefreshGList(&g1, a, NULL, 2);
    bar("RefreshGList", a);
    if (b) CloseWindow(b);
    CloseWindow(a);
    FreeMem(chip, sizeof(data));
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 3, 2, 1, HIRES, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    struct Screen *s;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    P_SECTION("old-look custom screen, pens 2/1");
    if ((s = OpenScreen(&ns)))
    {
        run(s, CUSTOMSCREEN, FALSE);
        run(s, CUSTOMSCREEN, TRUE);
        CloseScreen(s);
    }
    P_SECTION("Workbench screen");
    run(NULL, WBENCHSCREEN, FALSE);
    probe_flush();
    return 0;
}
