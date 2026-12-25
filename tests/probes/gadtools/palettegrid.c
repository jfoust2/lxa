/*
 * Probe: the grid of colour cells a GadTools PALETTE_KIND gadget picks.
 * GadToolsBox' demo (Fish 731, Oberon/AllInOneTest: 333x39, GTPA_Depth 4,
 * GTPA_IndicatorWidth 50) shows two rows of eight cells on 3.1.  Dumps the
 * gadgets for several sizes, depths and indicators.
 */
#include "gtprobe.h"

static void pal(const char *name, WORD w, WORD h, ULONG depth, Tag t2, ULONG d2)
{
    g_ng.ng_Width = w;
    g_ng.ng_Height = h;
    g_ng.ng_GadgetText = NULL;
    probe_kind(name, PALETTE_KIND, GTPA_Depth, depth, t2, d2, TAG_END);
}

/* the gadget in a window: pen runs along one row and one column through
 * the cells ("pen@start" relative to the gadget's corner) */
static Tag g_itag = TAG_IGNORE;
static ULONG g_idata;
static ULONG g_color;

static void px(const char *name, struct Screen *scr, WORD w, WORD h, ULONG depth, WORD rx, WORD ry)
{
    struct TagItem tags[4];
    struct Gadget *glist = NULL, *ctx, *g;
    struct Window *win;
    WORD i, last;

    tags[0].ti_Tag = GTPA_Depth; tags[0].ti_Data = depth;
    tags[1].ti_Tag = GTPA_Color; tags[1].ti_Data = g_color;
    tags[2].ti_Tag = g_itag;     tags[2].ti_Data = g_idata;
    tags[3].ti_Tag = TAG_END;    tags[3].ti_Data = 0;
    g_ng.ng_LeftEdge = 20; g_ng.ng_TopEdge = 4;
    g_ng.ng_Width = w; g_ng.ng_Height = h; g_ng.ng_GadgetText = NULL; g_ng.ng_Flags = 0;
    P_SECTION(name);
    ctx = CreateContext(&glist);
    g = ctx ? CreateGadgetA(PALETTE_KIND, ctx, &g_ng, tags) : NULL;
    win = g ? OpenWindowTags(NULL, WA_Left, 0, WA_Top, 12, WA_Width, scr->Width < 400 ? scr->Width : 400, WA_Height, 180,
                             WA_Gadgets, (ULONG)glist, WA_PubScreen, (ULONG)scr,
                             WA_Flags, WFLG_ACTIVATE | WFLG_BORDERLESS, TAG_END) : NULL;
    if (!win) {
        probe_s("no window\n");
    } else {
        GT_RefreshWindow(win, NULL);
        WaitTOF(); WaitTOF();
        probe_s("row "); probe_dec(ry); probe_s(":");
        for (last = -1, i = -2; i < w + 2; i++) {
            WORD pen = (WORD)ReadPixel(win->RPort, 20 + i, 4 + ry);
            if (pen != last) { probe_ch(' '); probe_dec(pen); probe_ch('@'); probe_dec(i); last = pen; }
        }
        probe_s("\ncolumn "); probe_dec(rx); probe_s(":");
        for (last = -1, i = -2; i < h + 2; i++) {
            WORD pen = (WORD)ReadPixel(win->RPort, 20 + rx, 4 + i);
            if (pen != last) { probe_ch(' '); probe_dec(pen); probe_ch('@'); probe_dec(i); last = pen; }
        }
        probe_ch('\n');
        CloseWindow(win);
    }
    FreeGadgets(glist);
    ng_reset();
}

/* depth 3 palettes of many sizes in one window: where does the second
 * colour's cell start (which gives the number of columns)? */
static void scan(const char *name, struct Screen *scr, WORD w0, WORD w1, WORD h0, WORD h1)
{
    struct TagItem tags[3];
    struct Window *win;
    WORD w, h, n = 0;

    tags[0].ti_Tag = GTPA_Depth; tags[0].ti_Data = 3;
    tags[1].ti_Tag = GTPA_Color; tags[1].ti_Data = 0;
    tags[2].ti_Tag = TAG_END;    tags[2].ti_Data = 0;
    P_SECTION(name);
    win = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 12, WA_Width, scr->Width < 400 ? scr->Width : 400,
                         WA_Height, 180, WA_PubScreen, (ULONG)scr,
                         WA_Flags, WFLG_ACTIVATE | WFLG_BORDERLESS, TAG_END);
    if (!win)
        return;
    for (w = w0; w <= w1; w++)
        for (h = h0; h <= h1; h++) {
            struct Gadget *glist = NULL, *ctx, *g;
            WORD x;

            g_ng.ng_LeftEdge = 4; g_ng.ng_TopEdge = 4;
            g_ng.ng_Width = w; g_ng.ng_Height = h; g_ng.ng_GadgetText = NULL; g_ng.ng_Flags = 0;
            ctx = CreateContext(&glist);
            g = ctx ? CreateGadgetA(PALETTE_KIND, ctx, &g_ng, tags) : NULL;
            if (g) {
                AddGList(win, glist, -1, -1, NULL);
                RefreshGList(glist, win, NULL, -1);
                for (x = 4; x < w; x++)
                    if (ReadPixel(win->RPort, 4 + x, 4 + 3) == 1)
                        break;
                probe_dec(w0 == w1 ? h : w); probe_ch(':'); probe_dec(x);
                probe_ch((++n % 12) ? ' ' : '\n');
                RemoveGList(win, glist, -1);
            }
            FreeGadgets(glist);
            SetAPen(win->RPort, 0);
            RectFill(win->RPort, 0, 0, win->Width - 1, win->Height - 1);
        }
    probe_ch('\n');
    CloseWindow(win);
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

    pal("333x39 depth 4 indicator width 50", 333, 39, 4, GTPA_IndicatorWidth, 50);
    pal("333x39 depth 4", 333, 39, 4, TAG_IGNORE, 0);
    pal("333x39 depth 3 indicator width 50", 333, 39, 3, GTPA_IndicatorWidth, 50);
    pal("333x39 depth 2 indicator width 50", 333, 39, 2, GTPA_IndicatorWidth, 50);
    pal("333x20 depth 4 indicator width 50", 333, 20, 4, GTPA_IndicatorWidth, 50);
    pal("333x60 depth 4 indicator width 50", 333, 60, 4, GTPA_IndicatorWidth, 50);
    pal("160x39 depth 4 indicator width 50", 160, 39, 4, GTPA_IndicatorWidth, 50);
    pal("120x120 depth 4", 120, 120, 4, TAG_IGNORE, 0);
    pal("60x200 depth 4", 60, 200, 4, TAG_IGNORE, 0);
    pal("200x39 depth 5", 200, 39, 5, TAG_IGNORE, 0);
    pal("333x39 depth 4 indicator height 10", 333, 39, 4, GTPA_IndicatorHeight, 10);
    pal("100x30 depth 1", 100, 30, 1, TAG_IGNORE, 0);
    pal("400x80 depth 5 indicator width 30", 400, 80, 5, GTPA_IndicatorWidth, 30);

    /* the Workbench screen has four colours: depth 2 shows them all */
    px("pixels 333x39 depth 2", scr, 333, 39, 2, 100, 12);
    px("pixels 100x39 depth 2", scr, 100, 39, 2, 20, 12);
    px("pixels 60x200 depth 2", scr, 60, 200, 2, 20, 30);
    px("pixels 60x200 depth 4", scr, 60, 200, 4, 20, 30);
    px("pixels 333x39 depth 4", scr, 333, 39, 4, 100, 12);
    px("pixels 120x120 depth 4", scr, 120, 120, 4, 20, 30);
    px("pixels 200x39 depth 5", scr, 200, 39, 5, 20, 12);
    px("pixels 333x60 depth 4", scr, 333, 60, 4, 100, 12);
    px("pixels 160x39 depth 4", scr, 160, 39, 4, 20, 12);
    px("pixels 333x39 depth 3", scr, 333, 39, 3, 100, 12);

    /* with an indicator */
    g_itag = GTPA_IndicatorWidth; g_idata = 50;
    px("pixels 333x39 depth 4 indicator width 50", scr, 333, 39, 4, 100, 12);
    px("pixels 333x39 depth 2 indicator width 50", scr, 333, 39, 2, 100, 12);
    /* Fish 929 MDPalette: the selected colour is not the background */
    g_color = 1; g_idata = 25;
    px("pixels 188x24 depth 2 indicator width 25, colour 1", scr, 188, 24, 2, 70, 12);
    px("pixels 100x12 depth 2 indicator width 25, colour 1", scr, 100, 12, 2, 40, 6);
    g_color = 0; g_idata = 50;
    px("pixels 120x120 depth 4 indicator width 50", scr, 120, 120, 4, 80, 30);
    g_itag = GTPA_IndicatorHeight; g_idata = 10;
    px("pixels 333x39 depth 4 indicator height 10", scr, 333, 39, 4, 100, 20);
    px("pixels 120x120 depth 4 indicator height 10", scr, 120, 120, 4, 20, 60);
    g_itag = TAG_IGNORE;

    /* does the grid follow the screen's pixel aspect? */
    {
        static const ULONG modes[4] = { 0x00000000, 0x00008004, 0x00008000, 0x00000004 };
        static const char *names[4] = { "lores 120x50 depth 4", "hires laced 120x50 depth 4",
                                        "hires 120x50 depth 4", "lores laced 120x50 depth 4" };
        static const char *names2[4] = { "lores 200x100 depth 3", "hires laced 200x100 depth 3",
                                         "hires 200x100 depth 3", "lores laced 200x100 depth 3" };
        WORD i;

        for (i = 0; i < 4; i++) {
            struct Screen *s2 = OpenScreenTags(NULL, SA_DisplayID, modes[i], SA_Depth, 4,
                                               SA_Title, (ULONG)"palettegrid", TAG_END);
            APTR vi = g_vi;

            if (!s2)
                continue;
            g_vi = GetVisualInfo(s2, TAG_END);
            ng_reset();     /* the NewGadget takes this screen's VisualInfo */
            px(names[i], s2, 120, 50, 4, 20, 12);
            px(names2[i], s2, 200, 100, 3, 20, 12);
            px("same screen, 100x100 depth 4", s2, 100, 100, 4, 20, 12);
            px("same screen, 150x40 depth 3", s2, 150, 40, 3, 20, 12);
            px("same screen, 160x60 depth 4", s2, 160, 60, 4, 20, 12);
            px("same screen, 150x64 depth 3", s2, 150, 64, 3, 20, 12);
            px("same screen, 150x76 depth 3", s2, 150, 76, 3, 20, 12);
            px("same screen, 150x90 depth 3", s2, 150, 90, 3, 20, 12);
            /* around the sizes where 3.1 changes the number of columns */
            scan("same screen, 150 wide, heights 24 to 27", s2, 150, 150, 24, 27);
            scan("same screen, 150 wide, heights 45 to 48", s2, 150, 150, 45, 48);
            scan("same screen, 150 wide, heights 85 to 88", s2, 150, 150, 85, 88);
            scan("same screen, 150 wide, heights 93 to 96", s2, 150, 150, 93, 96);
            scan("same screen, 50 high, widths 77 to 80", s2, 77, 80, 50, 50);
            scan("same screen, 50 high, widths 91 to 94", s2, 91, 94, 50, 50);
            scan("same screen, 50 high, widths 163 to 166", s2, 163, 166, 50, 50);
            FreeVisualInfo(g_vi);
            g_vi = vi;
            ng_reset();
            CloseScreen(s2);
        }
    }

    FreeVisualInfo(g_vi);
    UnlockPubScreen(NULL, scr);
    probe_flush();
    return 0;
}
