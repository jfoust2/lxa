/*
 * Probe: a listview whose GTLV_ShowSelected string gadget has a label
 * (Fish 480 TplEdit: "ENUM" below the string): how high the list is and
 * where the string gadget goes, for each place of the label.
 */
#include "gtprobe.h"

static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };

static void one(ULONG place, const char *label, WORD lh, WORD sh)
{
    struct Gadget *glist = NULL, *ctx, *sg, *lv, *g;

    ctx = CreateContext(&glist);
    g_ng.ng_LeftEdge = 100; g_ng.ng_TopEdge = 150; g_ng.ng_Width = 200; g_ng.ng_Height = sh;
    g_ng.ng_GadgetText = (UBYTE *)label; g_ng.ng_GadgetID = 8; g_ng.ng_Flags = place;
    sg = CreateGadget(STRING_KIND, ctx, &g_ng, GTST_MaxChars, 40, TAG_END);
    g_ng.ng_LeftEdge = 100; g_ng.ng_TopEdge = 40; g_ng.ng_Width = 200; g_ng.ng_Height = lh;
    g_ng.ng_GadgetText = NULL; g_ng.ng_GadgetID = 7; g_ng.ng_Flags = 0;
    lv = CreateGadget(LISTVIEW_KIND, sg, &g_ng, GTLV_Labels, (ULONG)&lv_list, GTLV_ShowSelected, (ULONG)sg, TAG_END);
    probe_dec(lh); probe_s("/"); probe_dec(sh); probe_ch(':');
    if (!lv)
        probe_s(" NULL");
    else
        for (g = glist; g; g = g->NextGadget)
            if (g->Width) {
                probe_s(" ("); probe_dec(g->LeftEdge); probe_ch(','); probe_dec(g->TopEdge); probe_ch(' ');
                probe_dec(g->Width); probe_ch('x'); probe_dec(g->Height);
                if (g->GadgetText) {
                    probe_s(" text "); probe_dec(g->GadgetText->LeftEdge); probe_ch(','); probe_dec(g->GadgetText->TopEdge);
                }
                probe_ch(')');
            }
    probe_ch('\n');
    FreeGadgets(glist);
}

int main(void)
{
    static const struct { const char *name; ULONG place; } p[] = {
        { "below", PLACETEXT_BELOW }, { "above", PLACETEXT_ABOVE }, { "left", PLACETEXT_LEFT },
        { "right", PLACETEXT_RIGHT }, { "in", PLACETEXT_IN }, { "default", 0 } };
    struct Screen *scr;
    WORD i, h;

    IntuitionBase = OpenLibrary("intuition.library", 39);
    GfxBase = OpenLibrary("graphics.library", 39);
    GadToolsBase = OpenLibrary("gadtools.library", 39);
    if (!IntuitionBase || !GfxBase || !GadToolsBase || !(scr = LockPubScreen(NULL)))
        return 20;
    g_ta = &ta;
    g_vi = GetVisualInfo(scr, TAG_END);
    lv_list.lh_Head = (struct Node *)&lv_list.lh_Tail;
    lv_list.lh_Tail = NULL;
    lv_list.lh_TailPred = (struct Node *)&lv_list.lh_Head;
    ng_reset();
    for (i = 0; i < 6; i++) {
        P_SECTION(p[i].name);
        for (h = 74; h < 84; h++)
            one(p[i].place, "ENUM", h, 16);
        one(p[i].place, "ENUM", 40, 14);
        one(p[i].place, "ENUM", 80, 14);
        one(p[i].place, "ENUM", 30, 14);
        one(p[i].place, NULL, 80, 16);
    }
    FreeVisualInfo(g_vi);
    UnlockPubScreen(NULL, scr);
    probe_flush();
    return 0;
}
