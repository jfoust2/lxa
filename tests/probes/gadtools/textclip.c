/*
 * Probe: TEXT_KIND and NUMBER_KIND gadgets whose text is wider than the
 * gadget, with and without a border and GTTX_Clipped, for the three
 * justifications: the box of the pixels they draw and a checksum; the same
 * after a change with GT_SetGadgetAttrs() (Fish 716 BCount).  And what
 * GT_RefreshWindow() draws over a GENERIC_KIND gadget with an image behind
 * a bordered TEXT_KIND gadget (reqtools' requesters).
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

struct Library *IntuitionBase;
struct Library *GfxBase;
struct Library *GadToolsBase;
static struct Window *w;
static APTR vi;

static void show(void)
{
    WORD x, y, x0 = 999, y0 = 999, x1 = -1, y1 = -1;
    ULONG h = 5381;

    for (y = 8; y < 46; y++)
        for (x = 88; x < 232; x++) {
            LONG p = ReadPixel(w->RPort, x, y);

            h = h * 33 + p;
            if (p) {
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                if (y < y0) y0 = y;
                if (y > y1) y1 = y;
            }
        }
    probe_ch(' '); probe_dec(x0); probe_ch(','); probe_dec(y0); probe_ch(' ');
    probe_dec(x1); probe_ch(','); probe_dec(y1); probe_ch(' '); probe_hex(h, 8);
}

static void one(ULONG kind, WORD width, int border, int clipped, int just, const char *text, const char *second)
{
    static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct NewGadget ng = { 100, 20, width, 14, NULL, &ta, 1, 0, vi, NULL };
    struct Gadget *list = NULL, *g;
    LONG n = 12345678, n2 = 42;

    SetRast(w->RPort, 0);
    probe_s(kind == TEXT_KIND ? "text " : "number "); probe_dec(width);
    probe_s(border ? " border" : ""); probe_s(clipped > 0 ? " clipped" : clipped ? " not clipped" : "");
    probe_s(just == GTJ_RIGHT ? " right" : just == GTJ_CENTER ? " center" : " left"); probe_ch(':');
    if (kind == TEXT_KIND)
        g = CreateGadget(TEXT_KIND, CreateContext(&list), &ng, GTTX_Text, (ULONG)text, GTTX_Border, border,
                         GTTX_Justification, just, clipped ? GTTX_Clipped : TAG_IGNORE, clipped > 0, TAG_DONE);
    else
        g = CreateGadget(NUMBER_KIND, CreateContext(&list), &ng, GTNM_Number, n, GTNM_Border, border,
                         GTNM_Justification, just, clipped ? GTNM_Clipped : TAG_IGNORE, clipped > 0, TAG_DONE);
    if (!g) {
        probe_s(" none\n");
        return;
    }
    AddGList(w, list, ~0, -1, NULL);
    RefreshGList(list, w, NULL, -1);
    GT_RefreshWindow(w, NULL);
    show();
    GT_SetGadgetAttrs(g, w, NULL, kind == TEXT_KIND ? GTTX_Text : GTNM_Number, kind == TEXT_KIND ? (ULONG)second : n2, TAG_DONE);
    show();
    GT_SetGadgetAttrs(g, w, NULL, kind == TEXT_KIND ? GTTX_Text : GTNM_Number, kind == TEXT_KIND ? (ULONG)text : n, TAG_DONE);
    show();
    probe_ch('\n');
    RemoveGList(w, list, -1);
    FreeGadgets(list);
}

static void generic(void)
{
    static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };
    static struct Image im = { 90, 10, 140, 34, 0, NULL, 0, 3, NULL };
    struct NewGadget ng = { 100, 20, 100, 14, NULL, &ta, 1, 0, vi, NULL };
    struct Gadget *list = NULL, *g;

    SetRast(w->RPort, 0);
    probe_s("generic behind text:");
    g = CreateGadget(TEXT_KIND, CreateContext(&list), &ng, GTTX_Border, TRUE, TAG_DONE);
    ng.ng_Width = ng.ng_Height = ng.ng_LeftEdge = ng.ng_TopEdge = 0;
    g = CreateGadget(GENERIC_KIND, g, &ng, TAG_DONE);
    g->GadgetType |= GTYP_BOOLGADGET;
    g->Flags |= GFLG_GADGIMAGE | GFLG_GADGHNONE;
    g->GadgetRender = &im;
    AddGList(w, list, ~0, -1, NULL);
    RefreshGadgets(list, w, NULL);
    show();
    GT_RefreshWindow(w, NULL);
    show();
    SetRast(w->RPort, 0);
    GT_RefreshWindow(w, NULL);
    show();
    probe_ch('\n');
    RemoveGList(w, list, -1);
    FreeGadgets(list);
}

int main(void)
{
    struct Screen *s;
    int k, b, c, j;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    GadToolsBase = OpenLibrary("gadtools.library", 37);
    s = LockPubScreen(NULL);
    vi = GetVisualInfo(s, TAG_DONE);
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 300, WA_Height, 100, WA_Flags, WFLG_BORDERLESS, TAG_DONE);
    for (k = 0; k < 2; k++)
        for (b = 0; b < 2; b++)
            for (c = -1; c < 2; c++)
                for (j = 0; j < 3; j++) {
                    one(k ? NUMBER_KIND : TEXT_KIND, 50, b, c, j, "abcdefgh", "xy");
                    if (!k)
                        one(TEXT_KIND, 60, b, c, j, "      0.", "     12.");
                }
    generic();
    CloseWindow(w);
    FreeVisualInfo(vi);
    UnlockPubScreen(NULL, s);
    probe_flush();
    return 0;
}
