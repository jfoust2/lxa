/*
 * Probe: STRING_KIND, INTEGER_KIND and TEXT_KIND gadgets taller than their
 * font needs (Fish 922 AllKindsDemo: 19 rows), and the arrows of very low
 * scrollers: rows of the window that hold text pixels.
 */
#include "gtprobe.h"

static void one(const char *name, ULONG kind, WORD h, Tag tag, ULONG data)
{
    struct Gadget *glist = NULL, *ctx, *g;
    struct Window *w;
    WORD x, y;

    P_SECTION(name);
    ctx = CreateContext(&glist);
    g_ng.ng_LeftEdge = 100; g_ng.ng_TopEdge = 20; g_ng.ng_Width = 60; g_ng.ng_Height = h;
    g_ng.ng_GadgetText = NULL;
    g = ctx ? CreateGadget(kind, ctx, &g_ng, tag, data, TAG_END) : NULL;
    w = g ? OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 300, WA_Height, 80,
                           WA_Gadgets, (ULONG)glist, WA_Flags, WFLG_ACTIVATE | WFLG_BORDERLESS, TAG_END) : NULL;
    if (!w) {
        probe_s("NULL\n");
    } else {
        dump_glist("", glist);
        GT_RefreshWindow(w, NULL);
        WaitTOF(); WaitTOF();
        for (y = 18; y < 20 + h + 2; y++) {
            for (x = 98; x < 162; x++)
                probe_ch(".#o+"[ReadPixel(w->RPort, x, y) & 3]);
            probe_ch('\n');
        }
        CloseWindow(w);
    }
    FreeGadgets(glist);
    ng_reset();
}

/* the two arrow buttons of scrollers of many sizes */
static void arrows(const char *name, ULONG freedom)
{
    static const WORD across[] = { 8, 9, 10, 11, 12, 14, 16, 18, 20, 24 };
    struct Window *w;
    WORD i, a, x, y;

    P_SECTION(name);
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 300, WA_Height, 80,
                       WA_Flags, WFLG_ACTIVATE | WFLG_BORDERLESS, TAG_END);
    if (!w)
        return;
    for (i = 0; i < 10; i++)
        for (a = 5; a <= 20; a += (a < 12 ? 1 : 4)) {
            struct Gadget *glist = NULL, *ctx, *g;
            WORD bw, bh, L, T;

            ctx = CreateContext(&glist);
            g_ng.ng_LeftEdge = 10; g_ng.ng_TopEdge = 5; g_ng.ng_GadgetText = NULL;
            g_ng.ng_Width = freedom == LORIENT_HORIZ ? 80 : across[i];
            g_ng.ng_Height = freedom == LORIENT_HORIZ ? across[i] : 70;
            g = ctx ? CreateGadget(SCROLLER_KIND, ctx, &g_ng, GTSC_Total, 1, GTSC_Visible, 1,
                                   GTSC_Arrows, a, PGA_Freedom, freedom, TAG_END) : NULL;
            bw = freedom == LORIENT_HORIZ ? a : across[i];
            bh = freedom == LORIENT_HORIZ ? across[i] : a;
            probe_s("button "); probe_dec(bw); probe_ch('x'); probe_dec(bh);
            if (!g) { probe_s(" NULL\n"); FreeGadgets(glist); continue; }
            probe_ch('\n');
            SetRast(w->RPort, 0);
            AddGList(w, glist, -1, -1, NULL);
            RefreshGList(glist, w, NULL, -1);
            WaitTOF();
            L = 10 + g_ng.ng_Width - bw; T = 5 + g_ng.ng_Height - bh;
            for (y = 0; y < bh; y++) {
                /* left/up button, then right/down button */
                for (x = 0; x < bw; x++)
                    probe_ch(".#o+"[ReadPixel(w->RPort, L + x - (freedom == LORIENT_HORIZ ? bw : 0), T + y - (freedom == LORIENT_HORIZ ? 0 : bh)) & 3]);
                probe_ch(' ');
                for (x = 0; x < bw; x++)
                    probe_ch(".#o+"[ReadPixel(w->RPort, L + x, T + y) & 3]);
                probe_ch('\n');
            }
            RemoveGList(w, glist, -1);
            FreeGadgets(glist);
        }
    CloseWindow(w);
    ng_reset();
}

int main(void)
{
    static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct Screen *scr;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 39);
    GadToolsBase = OpenLibrary((STRPTR)"gadtools.library", 39);
    if (!IntuitionBase || !GfxBase || !GadToolsBase)
        return 20;
    scr = LockPubScreen(NULL);
    if (!scr)
        return 20;
    g_ta = &ta;
    g_vi = GetVisualInfo(scr, TAG_END);
    ng_reset();
    one("string 14", STRING_KIND, 14, GTST_String, (ULONG)"Ag");
    one("string 19", STRING_KIND, 19, GTST_String, (ULONG)"Ag");
    one("string 20", STRING_KIND, 20, GTST_String, (ULONG)"Ag");
    one("string 10", STRING_KIND, 10, GTST_String, (ULONG)"Ag");
    one("integer 23", INTEGER_KIND, 23, GTIN_Number, 42);
    one("text 23", TEXT_KIND, 23, GTTX_Text, (ULONG)"Ag");
    arrows("horizontal", LORIENT_HORIZ);
    arrows("vertical", LORIENT_VERT);
    FreeVisualInfo(g_vi);
    UnlockPubScreen(NULL, scr);
    probe_flush();
    return 0;
}
