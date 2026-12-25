/*
 * Probe: AddGList(), RemoveGList(), AddGadget() and RemoveGadget() with the
 * gadgets of a requester, before and after Request() (Fish 668 Textra adds
 * its welcome texts as gadgets of the open requester): which list they
 * join, the position returned and whether they are drawn.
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

static struct Window *w;
static struct Requester rq;
static struct Gadget g[4];
static struct IntuiText t[4];

static void setup(UWORD type)
{
    WORD i;

    memset(g, 0, sizeof(g));
    for (i = 0; i < 4; i++) {
        t[i].FrontPen = 2; t[i].DrawMode = JAM1; t[i].IText = (UBYTE *)"HHHH";
        g[i].LeftEdge = 10; g[i].TopEdge = 4 + 10 * i; g[i].Width = 40; g[i].Height = 9;
        g[i].Flags = GFLG_GADGHNONE; g[i].GadgetType = GTYP_BOOLGADGET | type;
        g[i].GadgetText = &t[i]; g[i].GadgetID = i + 1;
        g[i].NextGadget = i < 3 ? &g[i + 1] : NULL;
    }
    InitRequester(&rq);
    rq.LeftEdge = 100; rq.TopEdge = 15; rq.Width = 80; rq.Height = 50; rq.BackFill = 1;
}

static void list(const char *name, struct Gadget *x)
{
    probe_s(name); probe_ch('[');
    for (; x; x = x->NextGadget)
        if (!(x->GadgetType & GTYP_SYSGADGET))
            probe_dec(x->GadgetID);
    probe_s("] ");
}

static void show(const char *what, LONG r)
{
    WORD i, x, y, n;

    Delay(5);
    probe_s(what); probe_s(" = "); probe_dec(r); probe_s(": ");
    list("window", w->FirstGadget);
    list("requester", rq.ReqGadget);
    probe_s("drawn");
    for (i = 0; i < 4; i++) {
        for (n = 0, y = 0; y < 8; y++)
            for (x = 0; x < 32; x++)
                if (ReadPixel(&w->WScreen->RastPort, w->LeftEdge + 110 + x, w->TopEdge + 19 + 10 * i + y) == 2)
                    n++;
        probe_ch(' '); probe_dec(n);
    }
    probe_s(" in window");
    for (i = 0; i < 4; i++) {
        for (n = 0, y = 0; y < 8; y++)
            for (x = 0; x < 32; x++)
                if (ReadPixel(w->RPort, 10 + x, 4 + 10 * i + y) == 2)
                    n++;
        probe_ch(' '); probe_dec(n);
    }
    probe_ch('\n');
}

static void begin(const char *name, UWORD type)
{
    P_SECTION(name);
    w = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 240, WA_Height, 80, WA_Flags, WFLG_ACTIVATE, TAG_END);
    setup(type);
}

int main(void)
{
    WORD k;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    for (k = 0; k < 2; k++) {
        UWORD type = k ? 0 : GTYP_REQGADGET;

        begin(k ? "no REQGADGET, open requester" : "REQGADGET, open requester", type);
        show("Request", Request(&rq, w));
        show("AddGList all", AddGList(w, g, (UWORD)-1, -1, &rq));
        RefreshGList(g, w, &rq, -1);
        show("RefreshGList", 0);
        show("RemoveGList 2 from the second", RemoveGList(w, &g[1], 2));
        show("AddGList 1 at 0", AddGList(w, &g[2], 0, 1, &rq));
        show("AddGList 1 at 1", AddGList(w, &g[1], 1, 1, &rq));
        show("RemoveGadget", RemoveGadget(w, &g[0]));
        if (k)      /* a requester gadget without a requester: undefined */
            show("AddGadget", AddGadget(w, &g[0], (UWORD)-1));
        EndRequest(&rq, w);
        show("EndRequest", 0);
        CloseWindow(w);

        begin(k ? "no REQGADGET, before Request" : "REQGADGET, before Request", type);
        show("AddGList all", AddGList(w, g, (UWORD)-1, -1, &rq));
        show("Request", Request(&rq, w));
        EndRequest(&rq, w);
        show("RemoveGList all", RemoveGList(w, g, -1));
        CloseWindow(w);

        begin(k ? "no REQGADGET, in ReqGadget" : "REQGADGET, in ReqGadget", type);
        rq.ReqGadget = g;
        show("Request", Request(&rq, w));
        probe_s("type "); probe_hex(g[0].GadgetType, 4); probe_ch('\n');
        show("RemoveGList 1", RemoveGList(w, &g[1], 1));
        SetAPen(rq.ReqLayer ? rq.ReqLayer->rp : w->RPort, 1);
        RectFill(rq.ReqLayer ? rq.ReqLayer->rp : w->RPort, 0, 0, 79, 49);
        RefreshGList(g, w, &rq, -1);
        show("RefreshGList", 0);
        EndRequest(&rq, w);
        CloseWindow(w);
    }
    probe_flush();
    return 0;
}
