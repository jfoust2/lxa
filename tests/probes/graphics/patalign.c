/*
 * Probe: what an area pattern is aligned to in a window.  A two-row pattern
 * (0x1111, 0x4444) is filled with RectFill() and AreaEnd() in windows at
 * different screen positions; for the first four rows of each fill the
 * probe prints the RastPort column (mod 4) of the dots.  Intuition's
 * ghosting of disabled gadgets and console.device's inactive cursor keep
 * their dither in step with the window, not with the screen.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfxmacros.h>
#include <graphics/rastport.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static UWORD ptrn[2] = { 0x1111, 0x4444 };
static UWORD ptrn4[4] = { 0x8000, 0x0800, 0x0080, 0x0008 };

static void rowsof(struct RastPort *rp, WORD x0, WORD y0, WORD n, WORD mod)
{
    WORD x, y;

    for (y = y0; y < y0 + n; y++) {
        char c = '-';
        for (x = x0; x < x0 + 16; x++)
            if (ReadPixel(rp, x, y) == 1) {
                c = (char)((x % mod) < 10 ? '0' + (x % mod) : 'a' + (x % mod) - 10);
                break;
            }
        probe_ch(c);
    }
}

static void one(WORD left, WORD top, ULONG flags)
{
    struct Window *w = OpenWindowTags(NULL, WA_Left, left, WA_Top, top, WA_Width, 200, WA_Height, 90,
                                      WA_Flags, flags, TAG_END);
    struct RastPort *rp;
    struct AreaInfo ai;
    struct TmpRas tr;
    static UBYTE abuf[5 * 8];
    PLANEPTR plane;

    if (!w)
        return;
    rp = w->RPort;
    probe_s("window at "); probe_dec(w->LeftEdge); probe_ch(','); probe_dec(w->TopEdge);

    SetAPen(rp, 1); SetBPen(rp, 0); SetDrMd(rp, JAM2);
    SetAfPt(rp, ptrn, 1);
    RectFill(rp, 20, 20, 59, 29);
    probe_s(": RectFill at 20,20 "); rowsof(rp, 20, 20, 4, 4);
    RectFill(rp, 21, 33, 59, 39);
    probe_s(" at 21,33 "); rowsof(rp, 21, 33, 4, 4);

    SetAfPt(rp, ptrn4, 2);
    RectFill(rp, 70, 20, 110, 29);
    probe_s(" 16x4 pattern at 70,20 "); rowsof(rp, 70, 20, 4, 16);

    plane = AllocRaster(200, 90);
    if (plane) {
        InitArea(&ai, abuf, 8);
        InitTmpRas(&tr, plane, RASSIZE(200, 90));
        rp->AreaInfo = &ai;
        rp->TmpRas = &tr;
        SetAfPt(rp, ptrn, 1);
        AreaMove(rp, 20, 50); AreaDraw(rp, 59, 50); AreaDraw(rp, 59, 59); AreaDraw(rp, 20, 59);
        AreaEnd(rp);
        probe_s(" AreaEnd at 20,50 "); rowsof(rp, 20, 50, 4, 4);
        rp->AreaInfo = NULL;
        rp->TmpRas = NULL;
        FreeRaster(plane, 200, 90);
    }
    SetAfPt(rp, NULL, 0);
    probe_ch('\n');
    CloseWindow(w);
}

int main(void)
{
    static const WORD pos[][2] = { { 0, 12 }, { 1, 12 }, { 2, 12 }, { 3, 12 }, { 0, 13 }, { 5, 14 }, { 16, 15 }, { 7, 15 } };
    WORD i;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    P_SECTION("borderless smart refresh windows");
    for (i = 0; i < 8; i++)
        one(pos[i][0], pos[i][1], WFLG_BORDERLESS);
    P_SECTION("GimmeZeroZero windows");
    for (i = 0; i < 4; i++)
        one(pos[i + 3][0], pos[i + 3][1], WFLG_GIMMEZEROZERO | WFLG_DRAGBAR);
    P_SECTION("simple refresh windows");
    for (i = 0; i < 3; i++)
        one(pos[i + 4][0], pos[i + 4][1], WFLG_BORDERLESS | WFLG_SIMPLE_REFRESH);
    probe_flush();
    return 0;
}
