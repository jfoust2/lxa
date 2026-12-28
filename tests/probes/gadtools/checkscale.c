/*
 * Probe: the check mark of CHECKBOX_KIND gadgets with GTCB_Scaled, as rows
 * of hex digits (bit n = column n), 26 pixels wide
 * (CHECKBOX_WIDTH) and 6 to 30 high.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <libraries/gadtools.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/gadtools_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase;
struct Library *GfxBase;
struct Library *GadToolsBase;

static void box(struct Window *w, APTR vi, WORD width, WORD height)
{
    static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct NewGadget ng = { 20, 20, width, height, NULL, &ta, 1, 0, vi, NULL };
    struct Gadget *list = NULL, *g;
    int x, y;

    SetRast(w->RPort, 0);
    g = CreateGadget(CHECKBOX_KIND, CreateContext(&list), &ng, GTCB_Scaled, TRUE, GTCB_Checked, TRUE, TAG_DONE);
    if (!g) {
        probe_s("no gadget\n");
        return;
    }
    probe_dec(width); probe_ch('x'); probe_dec(height); probe_s(": ");
    probe_dec(g->Width); probe_ch('x'); probe_dec(g->Height);
    AddGList(w, list, ~0, -1, NULL);
    RefreshGList(list, w, NULL, -1);
    GT_RefreshWindow(w, NULL);
    /* the mark is inside the frame */
    for (y = 1; y < g->Height - 1; y++) {
        ULONG lo = 0;

        for (x = 2; x < g->Width - 2; x++)
            if (ReadPixel(w->RPort, 20 + x, 20 + y) == 1)
                lo |= 1UL << x;
        probe_ch(' ');
        probe_hex(lo, 8);
    }
    probe_ch('\n');
    RemoveGList(w, list, -1);
    FreeGadgets(list);
}

int main(void)
{
    struct Screen *s;
    struct Window *w;
    APTR vi;
    int h;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    GadToolsBase = OpenLibrary("gadtools.library", 37);
    s = LockPubScreen(NULL);
    vi = GetVisualInfo(s, TAG_DONE);
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 200, WA_Height, 100, WA_Flags, WFLG_BORDERLESS, TAG_DONE);
    for (h = 6; h <= 30; h++)
        box(w, vi, 26, h);
    CloseWindow(w);
    FreeVisualInfo(vi);
    UnlockPubScreen(NULL, s);
    probe_flush();
    return 0;
}
