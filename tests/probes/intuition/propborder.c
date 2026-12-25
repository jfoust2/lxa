/*
 * Probe: an AUTOKNOB proportional gadget in a window's right border
 * (GACT_RIGHTBORDER, GFLG_RELRIGHT | GFLG_RELHEIGHT), as Fish 669 Leggi 2.0
 * has it: pixels of the border strip while the window is active and after
 * another window became active, on an old-look and on a new-look screen,
 * with and without PROPNEWLOOK / PROPBORDERLESS and for a full and a
 * quarter knob.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include <string.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

#define WW 200
#define WH 80

static void dump(struct Window *w)
{
    static char prev[40], cur[40];
    LONG x, y, n = 1;

    prev[0] = 0;
    for (y = 0; y <= WH; y++)
    {
        for (x = 0; x < 20; x++)
            cur[x] = y < WH ? "0123456789abcdef"[ReadPixel(w->RPort, WW - 20 + x, y) & 15] : 0;
        cur[x] = 0;
        if (prev[0] && !strcmp(prev, cur)) { n++; continue; }
        if (prev[0]) { probe_s("    "); probe_s(prev); probe_s(" x"); probe_dec(n); probe_ch('\n'); }
        strcpy(prev, cur); n = 1;
    }
}

static UWORD g_border = GACT_RIGHTBORDER;

static void one(struct Screen *s, struct Window *other, UWORD pflags, UWORD vbody)
{
    static struct Image knob;
    static struct PropInfo pi;
    static struct Gadget g;
    static struct NewWindow nw;
    struct Window *w;

    memset(&knob, 0, sizeof(knob));
    memset(&g, 0, sizeof(g));
    pi.Flags = pflags; pi.HorizPot = 0; pi.VertPot = 0; pi.HorizBody = 0xffff; pi.VertBody = vbody;
    g.LeftEdge = -13; g.TopEdge = 12; g.Width = 10; g.Height = -23;
    g.Flags = GFLG_RELRIGHT | GFLG_RELHEIGHT | GFLG_GADGIMAGE;
    g.Activation = GACT_RELVERIFY | GACT_IMMEDIATE | GACT_FOLLOWMOUSE | g_border;
    g.GadgetType = GTYP_PROPGADGET;
    g.GadgetRender = (APTR)&knob; g.SpecialInfo = (APTR)&pi;

    memset(&nw, 0, sizeof(nw));
    nw.LeftEdge = 10; nw.TopEdge = 20; nw.Width = WW; nw.Height = WH;
    nw.DetailPen = 0; nw.BlockPen = 1;
    nw.Flags = WFLG_SMART_REFRESH | WFLG_ACTIVATE | WFLG_SIZEGADGET | WFLG_DRAGBAR |
               WFLG_DEPTHGADGET | WFLG_CLOSEGADGET;
    nw.FirstGadget = &g;
    nw.Title = (UBYTE *)"propborder";
    nw.Screen = s;
    nw.MinWidth = 50; nw.MinHeight = 40; nw.MaxWidth = 640; nw.MaxHeight = 200;
    nw.Type = CUSTOMSCREEN;
    w = OpenWindow(&nw);
    if (!w) {
        probe_s("no window\n");
        return;
    }
    Delay(10);
    probe_s("  prop "); probe_hex(pflags, 4); probe_s(" body "); probe_hex(vbody, 4);
    probe_s(": BorderRight "); probe_dec(w->BorderRight);
    probe_s(" container "); probe_dec(pi.CWidth); probe_ch('x'); probe_dec(pi.CHeight);
    probe_s(" border "); probe_dec(pi.LeftBorder); probe_ch(','); probe_dec(pi.TopBorder);
    probe_s(" knob "); probe_dec(knob.LeftEdge); probe_ch(','); probe_dec(knob.TopEdge); probe_ch(' ');
    probe_dec(knob.Width); probe_ch('x'); probe_dec(knob.Height); probe_ch('\n');
    probe_s("   active\n");
    dump(w);
    ActivateWindow(other);
    Delay(15);
    probe_s("   inactive\n");
    dump(w);
    ActivateWindow(w);
    Delay(15);
    probe_s("   active again\n");
    dump(w);
    CloseWindow(w);
    Delay(5);
}

static void screen(const char *label, struct Screen *s)
{
    struct Window *other;

    if (!s)
        return;
    other = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Left, 300, WA_Top, 20,
                           WA_Width, 100, WA_Height, 40, WA_Title, (ULONG)"other",
                           WA_DragBar, TRUE, TAG_END);
    if (other) {
        P_SECTION(label);
        one(s, other, AUTOKNOB | FREEVERT, 0xffff);
        one(s, other, AUTOKNOB | FREEVERT, 0x4000);
        one(s, other, AUTOKNOB | FREEVERT | PROPNEWLOOK, 0xffff);
        one(s, other, AUTOKNOB | FREEVERT | PROPNEWLOOK, 0x4000);
        one(s, other, AUTOKNOB | FREEVERT | PROPBORDERLESS, 0x4000);
        one(s, other, AUTOKNOB | FREEVERT | PROPNEWLOOK | PROPBORDERLESS, 0x4000);
        /* in the border without saying so (Fish 843 BrowserII); the size
         * gadget makes the right border wide enough */
        g_border = 0;
        probe_s("  no border flag\n");
        one(s, other, AUTOKNOB | FREEVERT | PROPNEWLOOK, 0xffff);
        one(s, other, AUTOKNOB | FREEVERT, 0x4000);
        g_border = GACT_RIGHTBORDER;
        CloseWindow(other);
    }
    CloseScreen(s);
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    static UWORD pens[] = { 0xffff };

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    screen("old-look screen", OpenScreen(&ns));
    screen("new-look screen", OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200, SA_Depth, 2,
                                             SA_Pens, (ULONG)pens, TAG_END));
    probe_flush();
    return 0;
}
