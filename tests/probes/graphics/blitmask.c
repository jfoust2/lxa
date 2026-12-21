/*
 * Probe: the destination RastPort's write mask (rp->Mask) in ClipBlit()
 * and BltBitMapRastPort(), into a plain RastPort and into a window.
 * The source is a 3-plane BitMap whose planes all point at one bitplane,
 * as Sculpt 3D draws its vertices: a clear pass (minterm 0x20, Mask 0xff)
 * and a set pass (minterm 0xe0, Mask 3) turn the brown background (pen 7)
 * into yellow (pen 3) where the source is set.
 */
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include <string.h>
#include "idump.h"

struct Library *IntuitionBase;
struct GfxBase *GfxBase;

static struct BitMap g_src;
static struct RastPort g_srcrp;

static void pens(const char *what, struct RastPort *rp, WORD x, WORD y)
{
    probe_s(what);
    probe_s(":");
    /* inside the source block (x..x+7), then just outside it */
    probe_ch(' ');
    probe_dec(ReadPixel(rp, x + 2, y + 2));
    probe_ch(' ');
    probe_dec(ReadPixel(rp, x + 7, y + 3));
    probe_ch(' ');
    probe_dec(ReadPixel(rp, x + 12, y + 2));
    probe_ch('\n');
}

static void fill(struct RastPort *rp, WORD x, WORD y)
{
    UBYTE mask = rp->Mask;

    rp->Mask = 0xff;
    SetAPen(rp, 7);
    SetDrMd(rp, JAM1);
    RectFill(rp, x, y, x + 15, y + 9);
    rp->Mask = mask;
}

/* the two passes, with ClipBlit or BltBitMapRastPort */
static void passes(const char *what, struct RastPort *rp, WORD x, WORD y, BOOL bbmrp)
{
    fill(rp, x, y);
    rp->Mask = 0xff;
    if (bbmrp)
        BltBitMapRastPort(&g_src, 0, 0, rp, x, y, 16, 10, 0x20);
    else
        ClipBlit(&g_srcrp, 0, 0, rp, x, y, 16, 10, 0x20);
    pens(what, rp, x, y);
    rp->Mask = 3;
    if (bbmrp)
        BltBitMapRastPort(&g_src, 0, 0, rp, x, y, 16, 10, 0xe0);
    else
        ClipBlit(&g_srcrp, 0, 0, rp, x, y, 16, 10, 0xe0);
    rp->Mask = 0xff;
    pens(what, rp, x, y);
}

int main(void)
{
    PLANEPTR plane;
    struct BitMap *dbm;
    struct RastPort drp;
    struct Screen *scr;
    struct Window *win;
    WORD i;

    IntuitionBase = OpenLibrary("intuition.library", 36);
    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 36);
    if (!IntuitionBase || !GfxBase)
        return 20;

    /* the source: 8 pixels set in each row of a 16x10 block */
    plane = AllocRaster(16, 10);
    if (!plane)
        return 20;
    for (i = 0; i < 10; i++)
    {
        plane[i * 2] = 0xff;
        plane[i * 2 + 1] = 0x00;
    }
    InitBitMap(&g_src, 3, 16, 10);
    g_src.Planes[0] = g_src.Planes[1] = g_src.Planes[2] = plane;
    InitRastPort(&g_srcrp);
    g_srcrp.BitMap = &g_src;

    /* a plain RastPort */
    dbm = AllocBitMap(64, 16, 3, BMF_CLEAR, NULL);
    if (!dbm)
        return 20;
    InitRastPort(&drp);
    drp.BitMap = dbm;
    passes("ClipBlit, no layer", &drp, 0, 0, FALSE);
    passes("BltBitMapRastPort, no layer", &drp, 32, 0, TRUE);

    /* a window on an 8-colour screen */
    scr = OpenScreenTags(NULL, SA_Depth, 3, SA_Width, 320, SA_Height, 200,
                         SA_Title, (ULONG)"blitmask", TAG_END);
    if (!scr)
        return 20;
    win = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)scr, WA_Left, 10, WA_Top, 20,
                         WA_Width, 200, WA_Height, 80, WA_Borderless, TRUE, TAG_END);
    if (!win)
        return 20;
    passes("ClipBlit, window", win->RPort, 10, 10, FALSE);
    passes("BltBitMapRastPort, window", win->RPort, 40, 10, TRUE);

    CloseWindow(win);
    CloseScreen(scr);
    FreeBitMap(dbm);
    FreeRaster(plane, 16, 10);
    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
