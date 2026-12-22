/*
 * Probe: which part of its box a string gadget clears when it draws its
 * text. Professional Draw's number box (13 high, topaz 9 screen) has its
 * Border's bottom line inside the gadget box; AmigaOS 3.1 keeps that
 * line. Draws a 62x20 string gadget whose Border runs along the inside
 * of its box and prints the pens of the box.
 */
#include <intuition/intuition.h>
#include <graphics/gfx.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "idump.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static SHORT xy[] = { 0, 0, 61, 0, 61, 19, 0, 19, 0, 0 };
static struct Border border = { 0, 0, 1, 0, JAM1, 5, xy, NULL };
static UBYTE buf[16] = "12";
static UBYTE undo[16];
static struct StringInfo si = { buf, undo, 0, 16, 0, 0, 0, 0, 0, 0, NULL, 0, NULL };
static struct Gadget gad = {
    NULL, 20, 10, 62, 20, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_STRGADGET,
    (APTR)&border, NULL, NULL, 0, (APTR)&si, 0, NULL
};

int main(void)
{
    struct Window *w;
    WORD x, y;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 120, WA_Height, 50,
                       WA_Flags, WFLG_BORDERLESS, TAG_END);
    if (!w)
        return 20;
    /* a pen-3 background shows what the gadget clears */
    SetAPen(w->RPort, 3);
    RectFill(w->RPort, 0, 0, 119, 49);
    AddGList(w, &gad, -1, 1, NULL);
    RefreshGList(&gad, w, NULL, 1);
    Delay(10);
    probe_s("font height ");
    probe_dec(w->RPort->TxHeight);
    probe_ch('\n');
    for (y = 8; y < 32; y++)
    {
        probe_dec(y);
        probe_s(y < 10 ? "  " : " ");
        for (x = 18; x < 82; x++)
            probe_ch((char)('0' + ReadPixel(w->RPort, x, y)));
        probe_ch('\n');
    }
    RemoveGList(w, &gad, 1);
    CloseWindow(w);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
