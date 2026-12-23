/*
 * Probe: a SIMPLE_REFRESH borderless backdrop window at the top of a custom
 * screen lies under the screen's title bar.  Its boolean gadget (text in
 * pen 255 = the screen's last pen) is drawn by OpenWindow into the hidden
 * area; ShowTitle(screen, FALSE) moves the bar behind the backdrop window.
 * Does Intuition redraw the uncovered gadget?  Fish BezSurf's button strip
 * ("Lines Curves Wire Shade Map Panel") is such a window: blank on lxa.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct IntuiText txt = { 255, 255, JAM1, 0, 1, NULL, (UBYTE *)"Lines", NULL };
static struct Gadget gad = { NULL, 0, 0, 40, 9, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_BOOLGADGET,
                             NULL, NULL, &txt, 0, NULL, 0, NULL };

static LONG count_pen(struct RastPort *rp, LONG pen)
{
    LONG x, y, n = 0;
    for (y = 0; y < 9; y++)
        for (x = 0; x < 40; x++)
            if (ReadPixel(rp, x, y) == pen) n++;
    return n;
}

int main(void)
{
    struct NewScreen ns = { 0, 0, 320, 200, 4, 0, 1, 0, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    struct NewWindow nw = { 0, 0, 320, 10, 3, 0, IDCMP_GADGETUP,
                            WFLG_BACKDROP | WFLG_BORDERLESS | WFLG_SIMPLE_REFRESH | WFLG_NOCAREREFRESH,
                            &gad, NULL, NULL, NULL, NULL, 10, 10, 320, 10, CUSTOMSCREEN };
    struct Screen *s;
    struct Window *w;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase) return 20;

    s = OpenScreen(&ns);
    if (!s) return 20;
    nw.Screen = s;
    w = OpenWindow(&nw);
    if (!w) { CloseScreen(s); return 20; }
    Delay(10);

    P_LONG("window BorderTop", w->BorderTop);
    P_LONG("pen 15 pixels in the gadget under the bar", count_pen(&s->RastPort, 15));
    ShowTitle(s, FALSE);
    Delay(10);
    P_LONG("pen 15 pixels after ShowTitle(FALSE)", count_pen(&s->RastPort, 15));
    P_LONG("pen 15 pixels in the window's RastPort", count_pen(w->RPort, 15));
    ShowTitle(s, TRUE);
    Delay(10);
    P_LONG("pen 15 pixels after ShowTitle(TRUE)", count_pen(&s->RastPort, 15));

    CloseWindow(w);
    CloseScreen(s);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
