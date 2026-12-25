/*
 * Probe: a PROPNEWLOOK scroll bar in the right border (as Fish 668 Textra
 * has it: 16 wide, bordered) after OpenWindow(), NewModifyProp() with the
 * same and other values, a full refresh and activation changes.  Prints
 * the pens of the border's columns, equal rows counted.
 */
#include <intuition/intuition.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static void rows(struct Window *w, const char *what)
{
    WORD x, y, n = 0;
    char prev[24], cur[24];

    Delay(6);
    probe_s("  "); probe_s(what); probe_ch('\n');
    prev[0] = 0;
    for (y = 18; y < 63; y++, n++) {
        for (x = 0; x < 20; x++)
            cur[x] = '0' + (char)(ReadPixel(w->RPort, w->Width - 20 + x, y) & 3);
        cur[20] = 0;
        if (y == 62 || strcmp(prev, cur)) {
            if (prev[0]) { probe_s("    "); probe_s(prev); probe_s(" x"); probe_dec(n); probe_ch('\n'); }
            strcpy(prev, cur);
            n = 0;
        }
    }
}

static void run(const char *name, UWORD flags, UWORD body, UWORD act, WORD num)
{
    static struct Image knob;
    static struct PropInfo pi;
    static struct Gadget g;
    struct Window *w, *o;

    P_SECTION(name);
    memset(&knob, 0, sizeof(knob));
    memset(&g, 0, sizeof(g));
    memset(&pi, 0, sizeof(pi));
    pi.Flags = flags; pi.VertPot = 0; pi.HorizBody = 0xffff; pi.VertBody = body;
    g.LeftEdge = -15; g.TopEdge = 20; g.Width = 16; g.Height = 40; g.Flags = GFLG_GADGIMAGE | GFLG_RELRIGHT;
    g.Activation = GACT_RELVERIFY | GACT_IMMEDIATE | act; g.GadgetType = GTYP_PROPGADGET;
    g.GadgetRender = (APTR)&knob; g.SpecialInfo = (APTR)&pi;
    o = OpenWindowTags(NULL, WA_Left, 300, WA_Top, 20, WA_Width, 60, WA_Height, 30, TAG_END);
    w = OpenWindowTags(NULL, WA_Left, 30, WA_Top, 20, WA_Width, 200, WA_Height, 80, WA_Gadgets, (ULONG)&g,
                       WA_Flags, WFLG_ACTIVATE | WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET, TAG_END);
    if (!w || !o)
        return;
    rows(w, "open");
    NewModifyProp(&g, w, NULL, flags, 0, 0, 0xffff, body, num);
    rows(w, "NewModifyProp, same values");
    NewModifyProp(&g, w, NULL, flags, 0, 0x8000, 0xffff, body, num);
    rows(w, "NewModifyProp, pot 8000");
    ActivateWindow(w);
    rows(w, "ActivateWindow again");
    ActivateWindow(o);
    rows(w, "inactive");
    NewModifyProp(&g, w, NULL, flags, 0, 0x4000, 0xffff, body, num);
    rows(w, "inactive, NewModifyProp, pot 4000");
    ActivateWindow(w);
    rows(w, "active");
    RefreshGList(&g, w, NULL, 1);
    rows(w, "RefreshGList");
    CloseWindow(w);
    CloseWindow(o);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    run("bordered, full", AUTOKNOB | FREEVERT | PROPNEWLOOK, 0xffff, GACT_RIGHTBORDER, 1);
    run("bordered, full, numGad -1", AUTOKNOB | FREEVERT | PROPNEWLOOK, 0xffff, GACT_RIGHTBORDER, -1);
    run("bordered, quarter", AUTOKNOB | FREEVERT | PROPNEWLOOK, 0x4000, GACT_RIGHTBORDER, 1);
    run("borderless, quarter", AUTOKNOB | FREEVERT | PROPNEWLOOK | PROPBORDERLESS, 0x4000, GACT_RIGHTBORDER, 1);
    probe_flush();
    return 0;
}
