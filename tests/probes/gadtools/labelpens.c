/*
 * Probe: the pens and texts of gadget labels: NG_HIGHLABEL on a button
 * (Fish 875 ReqTools: the text stays black) and the other kinds, and
 * GT_Underscore in the labels of a mutual exclude gadget (Fish 742
 * CloseWD). Prints every IntuiText and counts the pixels drawn per pen.
 */
#include "gtprobe.h"
#include <clib/dos_protos.h>

static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };
static STRPTR us_labels[] = { (STRPTR)"T_ime", (STRPTR)"_Name", (STRPTR)"Plain", NULL };

static void run(struct Screen *scr, const char *name, ULONG kind, const char *text, ULONG flags, ULONG t1, ULONG d1, ULONG t2, ULONG d2)
{
    struct Gadget *glist = NULL, *ctx, *g;
    struct Window *w;
    WORD x, y;
    LONG n[4] = { 0, 0, 0, 0 };
    ULONG sum = 0;

    P_SECTION(name);
    ctx = CreateContext(&glist);
    g_ng.ng_LeftEdge = 90; g_ng.ng_TopEdge = 20; g_ng.ng_Width = 100; g_ng.ng_Height = 14;
    g_ng.ng_GadgetText = (UBYTE *)text; g_ng.ng_Flags = flags;
    g = CreateGadget(kind, ctx, &g_ng, t1, d1, t2, d2, TAG_END);
    if (!g) {
        probe_s("NULL\n");
        return;
    }
    for (g = glist; g; g = g->NextGadget) {
        struct IntuiText *t;
        for (t = g->GadgetText; t; t = t->NextText) {
            probe_s("text ["); probe_s((char *)t->IText); probe_s("] pens "); probe_dec(t->FrontPen); probe_ch(' ');
            probe_dec(t->BackPen); probe_s(" mode "); probe_dec(t->DrawMode); probe_s(" at "); probe_dec(t->LeftEdge);
            probe_ch(','); probe_dec(t->TopEdge); probe_s(" style ");
            probe_dec(t->ITextFont ? t->ITextFont->ta_Style : -1); probe_ch('\n');
        }
    }
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 300, WA_Height, 70, WA_Gadgets, (ULONG)glist,
                       WA_PubScreen, (ULONG)scr, WA_Flags, WFLG_BORDERLESS, TAG_END);
    if (w) {
        GT_RefreshWindow(w, NULL);
        Delay(5);
        for (y = 0; y < 70; y++)
            for (x = 0; x < 300; x++) {
                LONG p = ReadPixel(w->RPort, x, y) & 3;
                n[p]++;
                sum = sum * 5 + p;
            }
        probe_s("pixels");
        for (x = 0; x < 4; x++) { probe_ch(' '); probe_dec(n[x]); }
        probe_ch(' '); probe_hex(sum, 8); probe_ch('\n');
        CloseWindow(w);
    }
    FreeGadgets(glist);
}

int main(void)
{
    static const struct { const char *name; ULONG kind; } k[] = {
        { "BUTTON", BUTTON_KIND }, { "CHECKBOX", CHECKBOX_KIND }, { "INTEGER", INTEGER_KIND }, { "CYCLE", CYCLE_KIND },
        { "SCROLLER", SCROLLER_KIND }, { "SLIDER", SLIDER_KIND }, { "STRING", STRING_KIND }, { "TEXT", TEXT_KIND } };
    struct Screen *scr;
    WORD i;

    IntuitionBase = OpenLibrary("intuition.library", 39);
    GfxBase = OpenLibrary("graphics.library", 39);
    GadToolsBase = OpenLibrary("gadtools.library", 39);
    if (!IntuitionBase || !GfxBase || !GadToolsBase || !(scr = LockPubScreen(NULL)))
        return 20;
    g_ta = &ta;
    g_vi = GetVisualInfo(scr, TAG_END);
    ng_reset();
    for (i = 0; i < 8; i++)
        run(scr, k[i].name, k[i].kind, "_Label", NG_HIGHLABEL, GT_Underscore, '_', k[i].kind == CYCLE_KIND ? GTCY_Labels : TAG_IGNORE, (ULONG)cy_labels);
    run(scr, "BUTTON, text left", BUTTON_KIND, "_Label", NG_HIGHLABEL | PLACETEXT_LEFT, GT_Underscore, '_', TAG_IGNORE, 0);
    run(scr, "BUTTON, disabled", BUTTON_KIND, "_Label", NG_HIGHLABEL, GT_Underscore, '_', GA_Disabled, TRUE);
    run(scr, "MX with underscores", MX_KIND, NULL, 0, GT_Underscore, '_', GTMX_Labels, (ULONG)us_labels);
    run(scr, "MX, highlighted, left", MX_KIND, NULL, NG_HIGHLABEL | PLACETEXT_LEFT, GT_Underscore, '_', GTMX_Labels, (ULONG)us_labels);
    run(scr, "MX, right", MX_KIND, NULL, PLACETEXT_RIGHT, GT_Underscore, '_', GTMX_Labels, (ULONG)us_labels);
    run(scr, "MX without the tag", MX_KIND, NULL, PLACETEXT_RIGHT, TAG_IGNORE, 0, GTMX_Labels, (ULONG)us_labels);
    FreeVisualInfo(g_vi);
    UnlockPubScreen(NULL, scr);
    probe_flush();
    return 0;
}
