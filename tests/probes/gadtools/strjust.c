/*
 * Probe: where centred and right justified text stands in a GadTools
 * string gadget (GTST/STRINGA_Justification) whose width is not a whole
 * number of characters: inactive, active, empty, short and too long.
 * Prints where the pens change along two rows of the gadget.
 */
#include <intuition/intuition.h>
#include <intuition/sghooks.h>
#include <intuition/gadgetclass.h>
#include <libraries/gadtools.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/gadtools_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;
struct Library *GadToolsBase;

static struct TextAttr topaz = { (STRPTR)"topaz.font", 8, 0, 0 };

static void run(struct Screen *scr, APTR vi, const char *name, const char *text, ULONG just, WORD width, ULONG max, BOOL active)
{
    struct NewGadget ng;
    struct Gadget *glist = NULL, *ctx, *g;
    struct Window *w;
    WORD x, y, last;

    memset(&ng, 0, sizeof(ng));
    ng.ng_LeftEdge = 10; ng.ng_TopEdge = 4; ng.ng_Width = width; ng.ng_Height = 14;
    ng.ng_TextAttr = &topaz; ng.ng_VisualInfo = vi;
    ctx = CreateContext(&glist);
    g = CreateGadget(STRING_KIND, ctx, &ng, GTST_String, (ULONG)text, GTST_MaxChars, max,
                     STRINGA_Justification, just, TAG_DONE);
    if (!g)
        return;
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 140, WA_Height, 22, WA_Gadgets, (ULONG)glist,
                       WA_PubScreen, (ULONG)scr, WA_Flags, WFLG_BORDERLESS | WFLG_ACTIVATE, TAG_END);
    if (!w)
        return;
    GT_RefreshWindow(w, NULL);
    if (active)
        ActivateGadget(g, w, NULL);
    Delay(10);
    P_SECTION(name);
    for (y = 7; y < 14; y += 6) {
        probe_s("row "); probe_dec(y); probe_ch(':');
        for (last = -1, x = 0; x < 140; x++) {
            WORD p = (WORD)ReadPixel(w->RPort, x, y);
            if (p != last) { probe_ch(' '); probe_dec(p); probe_ch('@'); probe_dec(x); last = p; }
        }
        probe_ch('\n');
    }
    CloseWindow(w);
    FreeGadgets(glist);
}

int main(void)
{
    struct Screen *scr;
    APTR vi;
    WORD a;

    IntuitionBase = OpenLibrary("intuition.library", 39);
    GfxBase = OpenLibrary("graphics.library", 39);
    GadToolsBase = OpenLibrary("gadtools.library", 39);
    if (!IntuitionBase || !GfxBase || !GadToolsBase)
        return 20;
    scr = LockPubScreen(NULL);
    vi = GetVisualInfoA(scr, NULL);
    for (a = 0; a < 2; a++) {
        P_SECTION(a ? "active" : "inactive");
        run(scr, vi, "left", "HH", GACT_STRINGLEFT, 77, 20, a);
        run(scr, vi, "centred", "HH", GACT_STRINGCENTER, 77, 20, a);
        run(scr, vi, "centred, empty", "", GACT_STRINGCENTER, 77, 20, a);
        run(scr, vi, "centred, full", "HHHHHHHH", GACT_STRINGCENTER, 77, 20, a);
        run(scr, vi, "centred, too long", "HHHHHHHHHHHH", GACT_STRINGCENTER, 77, 20, a);
        run(scr, vi, "centred, MaxChars 3", "HH", GACT_STRINGCENTER, 77, 3, a);
        run(scr, vi, "right", "HH", GACT_STRINGRIGHT, 77, 20, a);
        run(scr, vi, "right, full", "HHHHHHHH", GACT_STRINGRIGHT, 77, 20, a);
        run(scr, vi, "right, empty", "", GACT_STRINGRIGHT, 77, 20, a);
    }
    FreeVisualInfo(vi);
    UnlockPubScreen(NULL, scr);
    probe_flush();
    return 0;
}
