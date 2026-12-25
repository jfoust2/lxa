/*
 * Probe: how the dither of a disabled GadTools gadget is aligned: gadgets
 * at odd and even places in windows at odd and even tops and lefts.
 * LightRAVE's disabled "Quantize" checkbox starts with the other row than
 * the screen's. Prints two rows of eight pixels at the same place of each
 * gadget, 1 where the dither set a pixel.
 */
#include "gtprobe.h"

int main(void)
{
    static const ULONG kinds[] = { CHECKBOX_KIND, BUTTON_KIND, STRING_KIND, CYCLE_KIND };
    static const char *names[] = { "checkbox", "button", "string", "cycle" };
    static const char *cyc[] = { " ", NULL };
    static WORD wt[] = { 11, 12, 13, 14 };
    static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct Screen *scr;
    WORD k, i, x, y;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 39);
    GadToolsBase = OpenLibrary((STRPTR)"gadtools.library", 39);
    if (!IntuitionBase || !GfxBase || !GadToolsBase)
        return 20;
    scr = LockPubScreen(NULL);
    g_ta = &ta;
    g_vi = GetVisualInfo(scr, TAG_END);
    ng_reset();
    for (k = 0; k < 4; k++) {
        P_SECTION(names[k]);
        for (i = 0; i < 8; i++) {
            struct TagItem tags[3];
            struct Gadget *glist = NULL, *ctx, *g;
            struct Window *w;
            WORD left = (i & 4) ? 41 : 40, top = 20 + (i >> 2);

            tags[0].ti_Tag = GA_Disabled; tags[0].ti_Data = TRUE;
            tags[1].ti_Tag = kinds[k] == CYCLE_KIND ? GTCY_Labels : TAG_IGNORE; tags[1].ti_Data = (ULONG)cyc;
            tags[2].ti_Tag = TAG_END;
            g_ng.ng_LeftEdge = left; g_ng.ng_TopEdge = top + (i & 1);
            g_ng.ng_Width = kinds[k] == CHECKBOX_KIND ? 26 : 60;
            g_ng.ng_Height = kinds[k] == CHECKBOX_KIND ? 11 : 14;
            g_ng.ng_GadgetText = NULL; g_ng.ng_Flags = 0;
            ctx = CreateContext(&glist);
            g = ctx ? CreateGadgetA(kinds[k], ctx, &g_ng, tags) : NULL;
            w = g ? OpenWindowTags(NULL, WA_Left, 10 + (i >> 2), WA_Top, wt[i & 3], WA_Width, 200, WA_Height, 60,
                                   WA_Gadgets, (ULONG)glist, WA_PubScreen, (ULONG)scr,
                                   WA_Flags, WFLG_ACTIVATE | WFLG_BORDERLESS, TAG_END) : NULL;
            if (!w) { probe_s("no window\n"); continue; }
            GT_RefreshWindow(w, NULL);
            WaitTOF(); WaitTOF();
            probe_s("window "); probe_dec(w->LeftEdge); probe_ch(','); probe_dec(w->TopEdge);
            probe_s(" gadget "); probe_dec(g_ng.ng_LeftEdge); probe_ch(','); probe_dec(g_ng.ng_TopEdge); probe_s(": ");
            for (y = 4; y < 6; y++) {
                for (x = 4; x < 12; x++)
                    probe_ch(ReadPixel(w->RPort, g_ng.ng_LeftEdge + x, g_ng.ng_TopEdge + y) ? '1' : '.');
                probe_ch(' ');
            }
            probe_ch('\n');
            CloseWindow(w);
            FreeGadgets(glist);
            ng_reset();
        }
    }
    UnlockPubScreen(NULL, scr);
    probe_flush();
    return 0;
}
