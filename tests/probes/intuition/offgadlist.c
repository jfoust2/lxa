/*
 * Probe: which gadgets OffGadget() and OnGadget() redraw: a list of four,
 * the second one switched, after the program has painted over all of them.
 */
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase = NULL;
struct Library *GfxBase = NULL;

static WORD pts[] = { 0,0, 29,0, 29,9, 0,9, 0,0 };
static struct Border box = { 0, 0, 1, 0, JAM1, 5, pts, NULL };
#define G(next, x, id) { next, x, 30, 30, 10, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_BOOLGADGET, (APTR)&box, NULL, NULL, 0, NULL, id, NULL }
static struct Gadget g4 = G(NULL, 160, 4), g3 = G(&g4, 120, 3), g2 = G(&g3, 80, 2), g1 = G(&g2, 40, 1);

static void show(struct Window *w, const char *what)
{
    struct Gadget *g;

    probe_s(what);
    probe_s(": drawn");
    for (g = &g1; g; g = g->NextGadget)
        if (ReadPixel(w->RPort, g->LeftEdge, 30) == 1)
        {
            probe_ch(' ');
            probe_dec(g->GadgetID);
        }
    probe_ch('\n');
    SetAPen(w->RPort, 2);
    RectFill(w->RPort, 30, 25, 220, 50);
}

int main(void)
{
    static struct NewWindow nw = { 20, 20, 300, 80, 0, 1, 0, WFLG_SMART_REFRESH | WFLG_ACTIVATE,
        &g1, NULL, (UBYTE *)"OffGadget", NULL, NULL, 100, 50, 640, 200, WBENCHSCREEN };
    struct Window *w;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    if ((w = OpenWindow(&nw)))
    {
        show(w, "opened");
        OffGadget(&g2, w, NULL);
        show(w, "OffGadget(2)");
        OnGadget(&g2, w, NULL);
        show(w, "OnGadget(2)");
        OnGadget(&g2, w, NULL);
        show(w, "OnGadget(2), already on");
        OffGadget(&g4, w, NULL);
        show(w, "OffGadget(4)");
        CloseWindow(w);
    }
    probe_flush();
    return 0;
}
