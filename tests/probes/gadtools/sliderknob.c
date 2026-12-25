/*
 * Probe: HorizPot, HorizBody and the knob's place of GadTools sliders and
 * scrollers for many ranges and levels (Fish 1000 PolyFit: the knob is one
 * pixel further right than lxa put it).
 */
#include "gtprobe.h"

static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };

static void prop(struct Gadget *g)
{
    for (; g; g = g->NextGadget)
        if ((g->GadgetType & GTYP_GTYPEMASK) == GTYP_PROPGADGET) {
            struct PropInfo *pi = (struct PropInfo *)g->SpecialInfo;
            struct Image *k = (struct Image *)g->GadgetRender;

            probe_ch(' '); probe_hex(pi->Flags & FREEHORIZ ? pi->HorizPot : pi->VertPot, 4);
            probe_ch('/'); probe_hex(pi->Flags & FREEHORIZ ? pi->HorizBody : pi->VertBody, 4);
            probe_ch('@'); probe_dec(k->LeftEdge); probe_ch(','); probe_dec(k->TopEdge);
            probe_ch(' '); probe_dec(k->Width); probe_ch('x'); probe_dec(k->Height); probe_ch(';');
        }
}

static void sl(struct Screen *scr, WORD width, LONG min, LONG max, LONG step)
{
    struct Gadget *glist = NULL, *ctx, *g;
    struct Window *w;
    LONG v;

    g_ng.ng_LeftEdge = 20; g_ng.ng_TopEdge = 10; g_ng.ng_Width = width; g_ng.ng_Height = 12; g_ng.ng_GadgetText = NULL;
    ctx = CreateContext(&glist);
    g = CreateGadget(SLIDER_KIND, ctx, &g_ng, GTSL_Min, min, GTSL_Max, max, GTSL_Level, min, TAG_END);
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 400, WA_Height, 40, WA_Gadgets, (ULONG)glist,
                       WA_PubScreen, (ULONG)scr, TAG_END);
    probe_s("slider "); probe_dec(width); probe_ch(' '); probe_dec(min); probe_s(".."); probe_dec(max); probe_ch(':');
    if (w && g)
        for (v = min; v <= max; v += step) {
            GT_SetGadgetAttrs(g, w, NULL, GTSL_Level, v, TAG_END);
            prop(glist);
        }
    probe_ch('\n');
    if (w)
        CloseWindow(w);
    FreeGadgets(glist);
}

static void sc(struct Screen *scr, WORD width, LONG total, LONG vis, LONG step)
{
    struct Gadget *glist = NULL, *ctx, *g;
    struct Window *w;
    LONG v;

    g_ng.ng_LeftEdge = 20; g_ng.ng_TopEdge = 10; g_ng.ng_Width = width; g_ng.ng_Height = 12; g_ng.ng_GadgetText = NULL;
    ctx = CreateContext(&glist);
    g = CreateGadget(SCROLLER_KIND, ctx, &g_ng, GTSC_Total, total, GTSC_Visible, vis, TAG_END);
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 400, WA_Height, 40, WA_Gadgets, (ULONG)glist,
                       WA_PubScreen, (ULONG)scr, TAG_END);
    probe_s("scroller "); probe_dec(width); probe_ch(' '); probe_dec(total); probe_ch('/'); probe_dec(vis); probe_ch(':');
    if (w && g)
        for (v = 0; v <= total - vis; v += step) {
            GT_SetGadgetAttrs(g, w, NULL, GTSC_Top, v, TAG_END);
            prop(glist);
        }
    probe_ch('\n');
    if (w)
        CloseWindow(w);
    FreeGadgets(glist);
}

int main(void)
{
    struct Screen *scr;

    IntuitionBase = OpenLibrary("intuition.library", 39);
    GfxBase = OpenLibrary("graphics.library", 39);
    GadToolsBase = OpenLibrary("gadtools.library", 39);
    if (!IntuitionBase || !GfxBase || !GadToolsBase || !(scr = LockPubScreen(NULL)))
        return 20;
    g_ta = &ta;
    g_vi = GetVisualInfo(scr, TAG_END);
    ng_reset();
    sl(scr, 145, 1, 9, 1);
    sl(scr, 145, 1, 10, 1);
    sl(scr, 144, 0, 8, 1);
    sl(scr, 145, 2, 9, 1);
    sl(scr, 145, 1, 20, 1);
    sl(scr, 100, 0, 3, 1);
    sl(scr, 100, 0, 255, 17);
    sl(scr, 200, -5, 5, 1);
    sl(scr, 60, 0, 15, 1);
    sl(scr, 300, 0, 1000, 77);
    sc(scr, 145, 10, 3, 1);
    sc(scr, 145, 9, 1, 1);
    sc(scr, 200, 100, 10, 9);
    sc(scr, 200, 500, 20, 48);
    FreeVisualInfo(g_vi);
    UnlockPubScreen(NULL, scr);
    probe_flush();
    return 0;
}
