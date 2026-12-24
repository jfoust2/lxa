/*
 * Probe: a WFLG_SUPER_BITMAP window whose BitMap was drawn before
 * OpenWindow().  Fish 574 NewZAP 3.3 hands OpenWindow() a prepared bitmap
 * (its labels, edit areas and buttons) and AmigaOS 3.1 shows it.  Prints
 * pens read through the window's RastPort, from the screen and from the
 * bitmap itself: after OpenWindow(), after drawing straight into the
 * bitmap, after CopySBitMap() and after drawing through the window
 * followed by SyncSBitMap().
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/layers_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;
struct Library *LayersBase;

#define BW 320
#define BH 100
#define WL 40
#define WT 30

static struct BitMap bm;
static struct RastPort brp;
static struct Window *w;

static void row(const char *label, WORD x, WORD y)
{
    probe_s(label);
    probe_s(" (");
    probe_dec(x);
    probe_s(",");
    probe_dec(y);
    probe_s("): window ");
    probe_dec(ReadPixel(w->RPort, x, y));
    probe_s(" screen ");
    probe_dec(ReadPixel(&w->WScreen->RastPort, WL + x, WT + y));
    probe_s(" bitmap ");
    probe_dec(ReadPixel(&brp, x, y));
    probe_ch('\n');
}

static void rows(void)
{
    row("pen 1 block", 30, 30);
    row("pen 3 block", 100, 30);
    row("pen 2 block", 170, 30);
    row("empty", 240, 30);
    row("later block", 30, 70);
    row("window block", 100, 70);
    row("title bar", 100, 3);
    row("left border", 1, 50);
    row("bottom border", 100, BH - 1);
    row("pen 1 under the title", 20, 5);
}

int main(void)
{
    static struct NewWindow nw;
    WORD i;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    LayersBase = OpenLibrary("layers.library", 37);
    if (!IntuitionBase || !GfxBase || !LayersBase)
        return 20;

    InitBitMap(&bm, 2, BW, BH);
    for (i = 0; i < 2; i++) {
        bm.Planes[i] = AllocRaster(BW, BH);
        if (!bm.Planes[i])
            return 20;
    }
    InitRastPort(&brp);
    brp.BitMap = &bm;
    SetRast(&brp, 0);
    SetAPen(&brp, 1); RectFill(&brp, 20, 20, 60, 40);
    SetAPen(&brp, 3); RectFill(&brp, 90, 20, 130, 40);
    SetAPen(&brp, 2); RectFill(&brp, 160, 20, 200, 40);
    SetAPen(&brp, 1); RectFill(&brp, 10, 2, 40, 8);      /* where the title bar will be */

    nw.LeftEdge = WL; nw.TopEdge = WT; nw.Width = BW; nw.Height = BH;
    nw.DetailPen = 0; nw.BlockPen = 1;
    nw.Flags = WFLG_SUPER_BITMAP | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET |
               WFLG_ACTIVATE;
    nw.Title = (UBYTE *)"superinit";
    nw.BitMap = &bm;
    nw.MinWidth = BW; nw.MinHeight = BH; nw.MaxWidth = BW; nw.MaxHeight = BH;
    nw.Type = WBENCHSCREEN;
    w = OpenWindow(&nw);
    if (!w)
        return 20;
    Delay(10);

    P_SECTION("window");
    P_BOOL("WFLG_SUPER_BITMAP", (w->Flags & WFLG_SUPER_BITMAP) != 0);
    P_BOOL("layer SuperBitMap is the bitmap", w->WLayer->SuperBitMap == &bm);
    P_HEX("layer flags", w->WLayer->Flags & (LAYERSIMPLE | LAYERSMART | LAYERSUPER));

    P_SECTION("after OpenWindow");
    rows();

    P_SECTION("after drawing into the bitmap");
    SetAPen(&brp, 3); RectFill(&brp, 20, 60, 60, 80);
    rows();

    P_SECTION("after CopySBitMap");
    LockLayerRom(w->WLayer);
    CopySBitMap(w->WLayer);
    UnlockLayerRom(w->WLayer);
    rows();

    P_SECTION("after drawing through the window");
    SetAPen(w->RPort, 2); RectFill(w->RPort, 90, 60, 130, 80);
    rows();

    P_SECTION("after SyncSBitMap");
    LockLayerRom(w->WLayer);
    SyncSBitMap(w->WLayer);
    UnlockLayerRom(w->WLayer);
    rows();

    P_SECTION("after RefreshWindowFrame");
    RefreshWindowFrame(w);
    rows();

    CloseWindow(w);
    P_SECTION("bitmap after CloseWindow");
    probe_s("pen 1 block "); probe_dec(ReadPixel(&brp, 30, 30));
    probe_s(" later block "); probe_dec(ReadPixel(&brp, 30, 70));
    probe_s(" window block "); probe_dec(ReadPixel(&brp, 100, 70));
    probe_s(" title bar "); probe_dec(ReadPixel(&brp, 100, 3));
    probe_ch('\n');
    for (i = 0; i < 2; i++)
        FreeRaster(bm.Planes[i], BW, BH);
    probe_flush();
    return 0;
}
