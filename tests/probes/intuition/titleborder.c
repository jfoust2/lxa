/*
 * Probe: what SetWindowTitles() repaints.  A sizing window on the Workbench
 * with proportional gadgets in its right and bottom borders (Scribble! 1.0)
 * and marks drawn by the program into every border through a GZZ-less
 * window's RastPort.  After SetWindowTitles() the gadgets and the marks in
 * the left, right and bottom borders must still be there.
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

static struct Image k1, k2;
static struct PropInfo p1 = { AUTOKNOB | FREEVERT, 0, 0, 0xffff, 0x8000 };
static struct PropInfo p2 = { AUTOKNOB | FREEHORIZ, 0, 0, 0x8000, 0xffff };
static struct Gadget g2 = { NULL, 16, -8, -48, 9, GFLG_GADGHNONE | GFLG_RELBOTTOM | GFLG_RELWIDTH,
                            GACT_BOTTOMBORDER | GACT_RELVERIFY, GTYP_PROPGADGET, (APTR)&k2, NULL, NULL, 0, (APTR)&p2, 2, NULL };
static struct Gadget g1 = { &g2, -15, 19, 16, -37, GFLG_GADGHNONE | GFLG_RELRIGHT | GFLG_RELHEIGHT,
                            GACT_RIGHTBORDER | GACT_RELVERIFY, GTYP_PROPGADGET, (APTR)&k1, NULL, NULL, 0, (APTR)&p1, 1, NULL };

static void row(struct Window *w, const char *name, WORD x0, WORD y0, WORD dx, WORD dy, WORD n)
{
    WORD i, run = 0;
    LONG prev = -1, c;

    probe_s("  "); probe_s(name); probe_s(":");
    for (i = 0; i <= n; i++)
    {
        c = i < n ? (LONG)ReadPixel(w->RPort, x0 + i * dx, y0 + i * dy) : -2;
        if (c == prev) { run++; continue; }
        if (prev >= 0) { probe_ch(' '); probe_dec(prev); probe_ch('*'); probe_dec(run); }
        prev = c; run = 1;
    }
    probe_ch('\n');
}

static void dump(struct Window *w, const char *when)
{
    probe_s(when); probe_ch('\n');
    row(w, "title row 5", 0, 5, 1, 0, w->Width);
    row(w, "left column 1", 1, 0, 0, 1, w->Height);
    row(w, "right column -8", w->Width - 8, 0, 0, 1, w->Height);
    row(w, "bottom row -4", 0, w->Height - 4, 1, 0, w->Width);
}

int main(void)
{
    static struct NewWindow nw = { 20, 20, 300, 100, 0, 1, 0,
        WFLG_SMART_REFRESH | WFLG_ACTIVATE | WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET |
        WFLG_SIZEBRIGHT | WFLG_SIZEBBOTTOM,
        &g1, NULL, (UBYTE *)"First", NULL, NULL, 100, 50, 640, 200, WBENCHSCREEN };
    struct Window *w;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    P_SECTION("SetWindowTitles() and the window's borders");
    if ((w = OpenWindow(&nw)))
    {
        Delay(10);
        /* the program's marks in the borders */
        SetAPen(w->RPort, 2);
        RectFill(w->RPort, 1, 40, 2, 44);                                 /* left */
        RectFill(w->RPort, w->Width - 10, 12, w->Width - 6, 14);          /* right, above the gadget */
        RectFill(w->RPort, 4, w->Height - 5, 10, w->Height - 3);          /* bottom, left of the gadget */
        RectFill(w->RPort, 120, 4, 126, 6);                               /* title bar */
        dump(w, "before");
        SetWindowTitles(w, (UBYTE *)"A second and longer title", (UBYTE *)-1);
        dump(w, "after SetWindowTitles(window title)");
        SetAPen(w->RPort, 2);
        RectFill(w->RPort, 120, 4, 126, 6);
        SetWindowTitles(w, (UBYTE *)-1, (UBYTE *)"A screen title");
        dump(w, "after SetWindowTitles(screen title only)");
        SetWindowTitles(w, NULL, (UBYTE *)-1);
        dump(w, "after SetWindowTitles(NULL)");
        CloseWindow(w);
    }
    probe_flush();
    return 0;
}
