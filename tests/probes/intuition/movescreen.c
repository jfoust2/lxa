/*
 * Probe: how far MoveScreen() and ScreenPosition() move a screen.  Moves the
 * Workbench and custom screens (hires, hires interlaced, a short lores one)
 * up and down by small and large amounts and prints TopEdge/LeftEdge after
 * each move.  VideoScape 3D moves the Workbench by -200 when it starts; on
 * 3.1 the Workbench stays at the top of the display.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/displayinfo.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <string.h>
#include "idump.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static void show(struct Screen *s, const char *what, LONG dx, LONG dy)
{
    probe_s(what);
    probe_s(" ");
    probe_dec(dx);
    probe_ch(',');
    probe_dec(dy);
    probe_s(" -> top=");
    probe_dec(s->TopEdge);
    probe_s(" left=");
    probe_dec(s->LeftEdge);
    probe_s(" vp=");
    probe_dec(s->ViewPort.DxOffset);
    probe_ch(',');
    probe_dec(s->ViewPort.DyOffset);
    probe_ch('\n');
}

static void moves(struct Screen *s, const char *name)
{
    static const WORD dys[] = { 0, -200, 50, 30, 1000, -1000, 5, -3 };
    int i;

    show(s, name, 0, 0);
    for (i = 1; i < (int)(sizeof(dys) / sizeof(dys[0])); i++)
    {
        MoveScreen(s, 0, dys[i]);
        show(s, "  move", 0, dys[i]);
    }
    MoveScreen(s, 40, 0);
    show(s, "  move", 40, 0);
    ScreenPosition(s, SPOS_ABSOLUTE, 0, 120, 0, 0);
    show(s, "  abs", 0, 120);
    ScreenPosition(s, SPOS_ABSOLUTE, 0, 900, 0, 0);
    show(s, "  abs", 0, 900);
    ScreenPosition(s, SPOS_ABSOLUTE, 0, -50, 0, 0);
    show(s, "  abs", 0, -50);
    ScreenPosition(s, SPOS_RELATIVE, 0, 70, 0, 0);
    show(s, "  rel", 0, 70);
    MoveScreen(s, 0, -1000);
}

static struct Screen *open_custom(WORD top, WORD w, WORD h, WORD d, UWORD modes)
{
    struct NewScreen ns;

    memset(&ns, 0, sizeof(ns));
    ns.TopEdge = top;
    ns.Width = w;
    ns.Height = h;
    ns.Depth = d;
    ns.DetailPen = 0;
    ns.BlockPen = 1;
    ns.ViewModes = modes;
    ns.Type = CUSTOMSCREEN;
    ns.DefaultTitle = (UBYTE *)"Probe";
    return OpenScreen(&ns);
}

int main(void)
{
    struct Screen *wb, *s;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;

    wb = LockPubScreen(NULL);
    if (wb)
    {
        ScreenToFront(wb);
        moves(wb, "wb");
        UnlockPubScreen(NULL, wb);
    }

    if ((s = open_custom(0, 640, 200, 2, HIRES)))
    {
        moves(s, "hires200");
        CloseScreen(s);
    }
    if ((s = open_custom(0, 640, 400, 2, HIRES | LACE)))
    {
        moves(s, "lace400");
        CloseScreen(s);
    }
    if ((s = open_custom(150, 320, 60, 2, 0)))
    {
        moves(s, "lores60");
        CloseScreen(s);
    }
    if ((s = open_custom(300, 320, 60, 2, 0)))
    {
        show(s, "opened at 300", 0, 0);
        CloseScreen(s);
    }
    if ((s = open_custom(300, 640, 200, 2, HIRES)))
    {
        show(s, "hires opened at 300", 0, 0);
        CloseScreen(s);
    }
    if ((s = open_custom(600, 640, 400, 2, HIRES | LACE)))
    {
        show(s, "lace opened at 600", 0, 0);
        CloseScreen(s);
    }
    if ((s = open_custom(256, 320, 60, 2, 0)))
    {
        show(s, "opened at 256", 0, 0);
        CloseScreen(s);
    }
    if ((s = open_custom(-40, 320, 60, 2, 0)))
    {
        show(s, "opened at -40", 0, 0);
        CloseScreen(s);
    }

    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
