/*
 * Probe: RefreshGList(), RemoveGList() and AddGList() with a count of 0 and
 * other odd counts (Fish 853 MapTrix refreshes its gadgets with 0), and
 * windows with negative WA_InnerWidth/WA_InnerHeight (Fish 948 VirusZ: -2)
 * or sizes too small for their borders.
 */
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase, *GfxBase;
static struct Gadget g[4];
static struct Image im[4];

static void mk(void)
{
    WORD i;
    for (i = 0; i < 4; i++) {
        UBYTE *p = (UBYTE *)&g[i]; WORD k;
        for (k = 0; k < (WORD)sizeof(g[i]); k++) p[k] = 0;
        im[i].Width = 10; im[i].Height = 5; im[i].Depth = 0; im[i].PlaneOnOff = 3; im[i].LeftEdge = im[i].TopEdge = 0; im[i].NextImage = NULL;
        g[i].LeftEdge = 10 + i * 20; g[i].TopEdge = 20; g[i].Width = 10; g[i].Height = 5; g[i].Flags = GFLG_GADGIMAGE | GFLG_GADGHNONE;
        g[i].GadgetType = GTYP_BOOLGADGET; g[i].GadgetRender = &im[i]; g[i].GadgetID = i + 1;
        g[i].NextGadget = i < 3 ? &g[i + 1] : NULL;
    }
}
static LONG chain(struct Window *w)
{
    struct Gadget *x; LONG n = 0;
    for (x = w->FirstGadget; x; x = x->NextGadget) if (!(x->GadgetType & GTYP_SYSGADGET)) n = n * 10 + x->GadgetID;
    return n;
}
static void drawn(struct Window *w)
{
    WORD i; probe_s(" drawn ");
    for (i = 0; i < 4; i++) probe_dec(ReadPixel(w->RPort, g[i].LeftEdge + 2, 22) == 3);
}
static void size(LONG iw, LONG ih, WORD how, ULONG flags)
{
    struct Window *w;
    ULONG tw = how == 0 ? WA_InnerWidth : WA_Width, th = how == 0 ? WA_InnerHeight : WA_Height;
    w = OpenWindowTags(NULL, WA_Left, 10, WA_Top, 20, tw, iw, th, ih, WA_Flags, flags, WA_AutoAdjust, TRUE, WA_Title, (ULONG)"T", TAG_END);
    probe_s(how ? "  size " : "  inner "); probe_dec(iw); probe_ch(','); probe_dec(ih); probe_s(" flags "); probe_hex(flags, 4); probe_s(": ");
    if (!w) { probe_s("no window\n"); return; }
    probe_dec(w->Width); probe_ch('x'); probe_dec(w->Height); probe_s(" borders "); probe_dec(w->BorderLeft); probe_ch(' '); probe_dec(w->BorderTop); probe_ch(' ');
    probe_dec(w->BorderRight); probe_ch(' '); probe_dec(w->BorderBottom); probe_ch('\n');
    CloseWindow(w);
}

int main(void)
{
    static const LONG counts[] = { -1, 0, 1, 2, 9, 65535, 65536, -2 };
    struct Window *w;
    WORD c;
#define F (WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET)

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    w = OpenWindowTags(NULL, WA_Left, 10, WA_Top, 20, WA_Width, 200, WA_Height, 60, WA_DragBar, TRUE, TAG_END);
    P_SECTION("RefreshGList count");
    for (c = 0; c < 8; c++) {
        mk(); AddGList(w, g, -1, -1, NULL);
        SetAPen(w->RPort, 0); RectFill(w->RPort, 5, 15, 150, 50);
        RefreshGList(g, w, NULL, counts[c]); WaitBlit();
        probe_s("  "); probe_dec(counts[c]); probe_ch(':'); drawn(w);
        probe_s(" removed "); probe_dec(RemoveGList(w, g, -1)); probe_ch('\n');
    }
    P_SECTION("AddGList and RemoveGList count");
    for (c = 0; c < 8; c++) {
        mk(); probe_s("  "); probe_dec(counts[c]); probe_s(": add "); probe_dec(AddGList(w, g, -1, counts[c], NULL)); probe_s(" chain "); probe_dec(chain(w));
        while (w->FirstGadget && RemoveGList(w, w->FirstGadget, -1) != -1 && w->FirstGadget) ;
        mk(); AddGList(w, g, -1, -1, NULL);
        probe_s(" remove "); probe_dec(RemoveGList(w, g, counts[c])); probe_s(" left "); probe_dec(chain(w)); probe_ch('\n');
        while (w->FirstGadget && RemoveGList(w, w->FirstGadget, -1) != -1 && w->FirstGadget) ;
    }
    CloseWindow(w);
    P_SECTION("odd window sizes");
    /* sizes that end up at 0 or below open as well on 3.1, with a Width or
     * Height of 0 or less; lxa makes those as large as the screen allows */
    size(100, -2, 0, F); size(100, 0, 0, F); size(-2, 20, 0, F); size(0, 0, 0, F);
    size(100, -2, 0, 0); size(100, -2, 0, WFLG_BORDERLESS); size(100, 5, 1, F); size(100, 1, 1, F); size(5, 50, 1, F);
    CloseLibrary(GfxBase); CloseLibrary(IntuitionBase);
    return 0;
}
