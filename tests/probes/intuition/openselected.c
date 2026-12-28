/*
 * Probe: gadgets that are GFLG_SELECTED when their window opens (in
 * NewWindow.FirstGadget or WA_Gadgets), with GADGHCOMP and with an image,
 * a border or nothing, and the same after RefreshGList(): the pens in the
 * middle and at the edge (Fish 922 ToggleDemo).
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct Image im = { 0, 0, 40, 12, 0, NULL, 0, 3, NULL }, im1 = { 2, 1, 30, 8, 0, NULL, 0, 1, NULL };
static WORD xy[] = { 0, 0, 39, 0, 39, 11, 0, 11, 0, 0 };
static struct Border bo = { 0, 0, 1, 0, JAM1, 5, xy, NULL };
static struct IntuiText it = { 1, 0, JAM1, 4, 2, NULL, (UBYTE *)"Txt", NULL };

static void pens(struct Window *w, struct Gadget *g)
{
    int i;

    for (i = 0; i < 6; i++, g++) {
        ULONG h = 5381;
        int x, y;

        for (y = 0; y < 14; y++)
            for (x = 0; x < 44; x++)
                h = h * 33 + ReadPixel(w->RPort, g->LeftEdge - 2 + x, g->TopEdge - 1 + y);
        probe_ch(' '); probe_hex(h, 8);
    }
    probe_ch('\n');
}

int main(void)
{
    static struct Gadget g[6];
    struct Window *w;
    int i, k;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    for (k = 0; k < 2; k++) {
        for (i = 0; i < 6; i++) {
            g[i].NextGadget = i < 5 ? &g[i + 1] : NULL;
            g[i].LeftEdge = 10 + i * 50; g[i].TopEdge = 20; g[i].Width = 40; g[i].Height = 12;
            g[i].Flags = GFLG_GADGHCOMP | (i < 5 ? GFLG_SELECTED : 0);
            g[i].Activation = GACT_TOGGLESELECT | GACT_RELVERIFY;
            g[i].GadgetType = GTYP_BOOLGADGET;
            g[i].GadgetRender = NULL;
            if (i == 0 || i == 1 || i == 5) { g[i].Flags |= GFLG_GADGIMAGE; g[i].GadgetRender = i == 1 ? &im1 : &im; }
            if (i == 2) g[i].GadgetRender = &bo;
            g[i].GadgetText = i == 3 ? NULL : &it;
        }
        w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 330, WA_Height, 50, WA_Gadgets, (ULONG)g,
                           WA_Activate, FALSE, k ? WA_SimpleRefresh : TAG_IGNORE, TRUE, TAG_DONE);
        Delay(10);
        probe_s("opened:"); pens(w, g);
        RefreshGList(g, w, NULL, -1);
        probe_s("refreshed:"); pens(w, g);
        g[0].Flags &= ~GFLG_SELECTED; g[5].Flags |= GFLG_SELECTED;
        RefreshGList(g, w, NULL, -1);
        probe_s("changed:"); pens(w, g);
        CloseWindow(w);
    }
    probe_flush();
    return 0;
}
