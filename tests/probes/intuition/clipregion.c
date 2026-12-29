/*
 * Probe: a program's clip region (InstallClipRegion()) and what Intuition
 * draws in the window.  Gizmoz MemoPad keeps one for its text and changes
 * the title and the gadgets in the borders with it installed.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/regions.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/layers_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase = NULL;
struct Library *GfxBase = NULL;
struct Library *LayersBase = NULL;

static struct Image k1;
static struct PropInfo p1 = { AUTOKNOB | FREEHORIZ, 0, 0, 0xffff, 0xffff };
static WORD boxpts[] = { 0,0, 29,0, 29,9, 0,9, 0,0 };
static struct Border box = { 0, 0, 1, 0, JAM1, 5, boxpts, NULL };
static struct Image img = { 0, 0, 20, 8, 0, NULL, 0, 3, NULL };
static UBYTE sbuf[20] = "text", ubuf[20];
static struct StringInfo si = { sbuf, ubuf, 0, 20 };
static struct Gadget g3 = { NULL, 150, 60, 60, 9, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_STRGADGET, NULL, NULL, NULL, 0, (APTR)&si, 3, NULL };
static struct Gadget g2 = { &g3, 150, 30, 30, 10, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_BOOLGADGET, (APTR)&box, NULL, NULL, 0, NULL, 2, NULL };
static struct Gadget g1 = { &g2, 60, -8, -90, 7, GFLG_GADGHNONE | GFLG_RELBOTTOM | GFLG_RELWIDTH,
                            GACT_BOTTOMBORDER | GACT_RELVERIFY, GTYP_PROPGADGET, (APTR)&k1, NULL, NULL, 0, (APTR)&p1, 1, NULL };
static struct IntuiText it = { 1, 0, JAM2, 0, 0, NULL, (UBYTE *)"itext", NULL };

static void row(struct Window *w, const char *name, WORD x0, WORD y0, WORD dx, WORD dy, WORD n)
{
    WORD i, run = 0;
    LONG prev = -1, c;
    struct RastPort rp;

    InitRastPort(&rp);              /* read the screen, not the clipped window */
    rp.BitMap = w->WScreen->RastPort.BitMap;
    probe_s("  "); probe_s(name); probe_s(":");
    for (i = 0; i <= n; i++)
    {
        c = i < n ? (LONG)ReadPixel(&rp, w->LeftEdge + x0 + i * dx, w->TopEdge + y0 + i * dy) : -2;
        if (c == prev) { run++; continue; }
        if (prev >= 0) { probe_ch(' '); probe_dec(prev); probe_ch('*'); probe_dec(run); }
        prev = c; run = 1;
    }
    probe_ch('\n');
}

static void dump(struct Window *w, const char *when)
{
    WaitBlit();
    probe_s(when); probe_ch('\n');
    row(w, "title row 5", 0, 5, 1, 0, w->Width);
    row(w, "bottom row -4", 0, w->Height - 4, 1, 0, w->Width);
    row(w, "left column 0", 0, 0, 0, 1, w->Height);
    row(w, "gadget row 30", 100, 30, 1, 0, 120);
    row(w, "string row 63", 145, 63, 1, 0, 70);
    row(w, "row 80", 4, 80, 1, 0, 200);
}

int main(void)
{
    static struct NewWindow nw = { 20, 20, 300, 100, 0, 1, 0,
        WFLG_SMART_REFRESH | WFLG_ACTIVATE | WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET |
        WFLG_SIZEBBOTTOM,
        &g1, NULL, (UBYTE *)"First", NULL, NULL, 100, 50, 640, 200, WBENCHSCREEN };
    struct Window *w;
    struct Region *r, *old;
    struct Rectangle rc = { 10, 15, 60, 40 };

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    LayersBase = OpenLibrary((STRPTR)"layers.library", 37);
    P_SECTION("a clip region and Intuition's drawing");
    if ((w = OpenWindow(&nw)))
    {
        Delay(10);
        r = NewRegion();
        OrRectRegion(r, &rc);
        dump(w, "opened");
        old = InstallClipRegion(w->WLayer, r);
        P_BOOL("old region NULL", old == NULL);
        SetWindowTitles(w, (UBYTE *)"A second title", (UBYTE *)-1);
        dump(w, "SetWindowTitles()");
        NewModifyProp(&g1, w, NULL, AUTOKNOB | FREEHORIZ, 0x4000, 0, 0x4000, 0xffff, 1);
        dump(w, "NewModifyProp()");
        ModifyProp(&g1, w, NULL, AUTOKNOB | FREEHORIZ, 0xffff, 0, 0x2000, 0xffff);
        dump(w, "ModifyProp()");
        P_BOOL("region still installed", w->WLayer->ClipRegion == r);
        SetAPen(w->RPort, 2);
        RectFill(w->RPort, 0, 0, w->Width - 1, w->Height - 1);
        dump(w, "RectFill() of the whole window");
        InstallClipRegion(w->WLayer, NULL);
        RectFill(w->RPort, 0, 0, w->Width - 1, w->Height - 1);
        InstallClipRegion(w->WLayer, r);
        dump(w, "RectFill() without the region");
        RefreshGList(&g2, w, NULL, 1);
        dump(w, "RefreshGList(boolean gadget)");
        RefreshGList(&g3, w, NULL, 1);
        dump(w, "RefreshGList(string gadget)");
        RefreshWindowFrame(w);
        dump(w, "RefreshWindowFrame()");
        DrawBorder(w->RPort, &box, 100, 78);
        DrawImage(w->RPort, &img, 140, 78);
        PrintIText(w->RPort, &it, 170, 78);
        dump(w, "DrawBorder(), DrawImage(), PrintIText()");
        InstallClipRegion(w->WLayer, NULL);
        RectFill(w->RPort, 4, 12, 200, 85);
        InstallClipRegion(w->WLayer, r);
        OffGadget(&g2, w, NULL);
        dump(w, "OffGadget()");
        OnGadget(&g2, w, NULL);
        dump(w, "OnGadget()");
        P_BOOL("region still installed", w->WLayer->ClipRegion == r);
        P_LONG("region MinX", r->bounds.MinX);
        P_LONG("region MaxX", r->bounds.MaxX);
        old = InstallClipRegion(w->WLayer, NULL);
        P_BOOL("old region returned", old == r);
        DisposeRegion(r);
        CloseWindow(w);
    }
    probe_flush();
    return 0;
}
