/*
 * Probe: how OpenWindow draws boolean gadgets that start out SELECTED, for
 * each highlight mode, with Border and with Image imagery: GADGHIMAGE draws
 * SelectRender, GADGHCOMP complements the box, GADGHBOX complements a frame,
 * GADGHNONE draws GadgetRender.  The pens under each gadget are printed.
 * (VistaPro's toggle buttons are SELECTED GADGHIMAGE gadgets with borders.)
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static WORD xy[] = { 0, 0, 19, 0, 19, 9, 0, 9, 0, 0 };
static struct Border normb = { 0, 0, 1, 0, JAM1, 5, xy, NULL };
static struct Border selb  = { 0, 0, 3, 0, JAM1, 5, xy, NULL };
/* one plane of solid data in chip RAM (the blitter reads it), drawn into
 * plane 0 (pen 1) normally and into plane 1 (pen 2) when selected */
static struct Image normi = { 0, 0, 20, 10, 1, NULL, 0x1, 0, NULL };
static struct Image seli  = { 0, 0, 20, 10, 1, NULL, 0x2, 0, NULL };

#define NG 8
static struct Gadget gads[NG];

static void row(struct RastPort *rp, struct Gadget *g, const char *name)
{
    WORD y;
    probe_s(name);
    probe_s(":");
    /* corner, edge middle, inside, centre */
    for (y = 0; y < 2; y++)
    {
        probe_ch(' ');
        probe_dec(ReadPixel(rp, g->LeftEdge + 0, g->TopEdge + y * 5));
        probe_ch(',');
        probe_dec(ReadPixel(rp, g->LeftEdge + 1, g->TopEdge + 1 + y * 3));
        probe_ch(',');
        probe_dec(ReadPixel(rp, g->LeftEdge + 10, g->TopEdge + 5));
    }
    probe_ch('\n');
}

int main(void)
{
    static const UWORD hl[4] = { GFLG_GADGHCOMP, GFLG_GADGHBOX, GFLG_GADGHIMAGE, GFLG_GADGHNONE };
    static const char *names[NG] = {
        "border HCOMP", "border HBOX", "border HIMAGE", "border HNONE",
        "image HCOMP", "image HBOX", "image HIMAGE", "image HNONE" };
    struct Window *w;
    int i;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase) return 20;

    {
        UWORD *idata = AllocMem(2 * 10 * 2, MEMF_CHIP);
        if (!idata) return 20;
        for (i = 0; i < 2 * 10; i++) idata[i] = 0xffff;
        normi.ImageData = seli.ImageData = idata;
    }

    for (i = 0; i < NG; i++)
    {
        struct Gadget *g = &gads[i];
        g->NextGadget = i + 1 < NG ? &gads[i + 1] : NULL;
        g->LeftEdge = 20 + (i % 4) * 40;
        g->TopEdge = 20 + (i / 4) * 20;
        g->Width = 20;
        g->Height = 10;
        g->Flags = hl[i % 4] | GFLG_SELECTED | (i >= 4 ? GFLG_GADGIMAGE : 0);
        g->Activation = GACT_RELVERIFY | GACT_TOGGLESELECT;
        g->GadgetType = GTYP_BOOLGADGET;
        g->GadgetRender = i >= 4 ? (APTR)&normi : (APTR)&normb;
        g->SelectRender = i >= 4 ? (APTR)&seli : (APTR)&selb;
        g->GadgetID = i;
    }

    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 200, WA_Height, 70,
                       WA_Borderless, TRUE, WA_Gadgets, (ULONG)&gads[0],
                       WA_IDCMP, 0, TAG_DONE);
    if (!w) { probe_s("no window\n"); return 20; }
    Delay(25);

    P_SECTION("selected at OpenWindow (corner,edge,inside x2 rows)");
    for (i = 0; i < NG; i++)
        row(w->RPort, &gads[i], names[i]);

    P_SECTION("after RefreshGList");
    RefreshGList(&gads[0], w, NULL, NG);
    for (i = 0; i < NG; i++)
        row(w->RPort, &gads[i], names[i]);

    CloseWindow(w);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
