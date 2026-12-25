/*
 * Probe: where a requester opens in a GIMMEZEROZERO window (Fish 461
 * DiskPrint) and in a normal one: its layer relative to the window, for
 * plain, POINTREL, negative and too large requesters, and where its
 * gadget is hit (drawn).
 */
#include <intuition/intuition.h>
#include <graphics/layers.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static void one(struct Window *w, const char *name, WORD l, WORD t, WORD wd, WORD ht, UWORD flags)
{
    static struct Requester rq;
    static struct Gadget g;
    static struct IntuiText it = { 2, 0, JAM1, 0, 0, NULL, (UBYTE *)"H", NULL };
    WORD x, y, fx = -1, fy = -1;

    InitRequester(&rq);
    memset(&g, 0, sizeof(g));
    g.LeftEdge = 5; g.TopEdge = 6; g.Width = 10; g.Height = 9; g.Flags = GFLG_GADGHNONE;
    g.GadgetType = GTYP_BOOLGADGET | GTYP_REQGADGET; g.GadgetText = &it;
    rq.LeftEdge = l; rq.TopEdge = t; rq.Width = wd; rq.Height = ht; rq.BackFill = 1; rq.Flags = flags;
    rq.RelLeft = l; rq.RelTop = t; rq.ReqGadget = &g;
    probe_s("  "); probe_s(name); probe_s(": ");
    if (!Request(&rq, w)) {
        probe_s("FALSE\n");
        return;
    }
    Delay(4);
    if (rq.ReqLayer) {
        probe_dec(rq.ReqLayer->bounds.MinX - w->LeftEdge); probe_ch(','); probe_dec(rq.ReqLayer->bounds.MinY - w->TopEdge);
        probe_ch(' '); probe_dec(rq.ReqLayer->bounds.MaxX - rq.ReqLayer->bounds.MinX + 1); probe_ch('x');
        probe_dec(rq.ReqLayer->bounds.MaxY - rq.ReqLayer->bounds.MinY + 1);
        for (y = 0; y < 100 && fy < 0; y++)
            for (x = 0; x < 200 && fy < 0; x++)
                if (ReadPixel(&w->WScreen->RastPort, rq.ReqLayer->bounds.MinX + x, rq.ReqLayer->bounds.MinY + y) == 2) {
                    fx = x; fy = y;
                }
        probe_s(" text at "); probe_dec(fx); probe_ch(','); probe_dec(fy);
    }
    probe_s(" edges "); probe_dec(rq.LeftEdge); probe_ch(','); probe_dec(rq.TopEdge); probe_ch('\n');
    EndRequest(&rq, w);
}

int main(void)
{
    static const ULONG fl[] = { 0, WFLG_GIMMEZEROZERO, WFLG_BORDERLESS };
    static const char *nm[] = { "normal", "GIMMEZEROZERO", "borderless" };
    struct Window *w;
    WORD i;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    for (i = 0; i < 3; i++) {
        P_SECTION(nm[i]);
        w = OpenWindowTags(NULL, WA_Left, 30, WA_Top, 20, WA_Width, 200, WA_Height, 100, WA_Title, i < 2 ? (ULONG)"T" : 0,
                           WA_Flags, fl[i] | WFLG_ACTIVATE | (i < 2 ? WFLG_SIZEGADGET | WFLG_DEPTHGADGET : 0), TAG_END);
        if (!w)
            continue;
        one(w, "20,30 60x20", 20, 30, 60, 20, 0);
        one(w, "0,0 60x20", 0, 0, 60, 20, 0);
        one(w, "-10,-5 60x20", -10, -5, 60, 20, 0);
        one(w, "160,85 60x20", 160, 85, 60, 20, 0);
        one(w, "300,150 60x20", 300, 150, 60, 20, 0);
        one(w, "0,0 300x200", 0, 0, 300, 200, 0);
        one(w, "10,10 180x90", 10, 10, 180, 90, 0);
        CloseWindow(w);
    }
    probe_flush();
    return 0;
}
