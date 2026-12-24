/*
 * Probe: where a GadTools slider puts its level text.  MiserPrint (Fish
 * 928) has an "LPI" slider whose level "14" stands directly left of the
 * slider on 3.1.  Dumps the gadgets for several GTSL_MaxLevelLen values,
 * level formats, placements and label texts.
 */
#include "gtprobe.h"

static void sl(const char *name, const char *label, ULONG ngflags, const char *fmt,
               ULONG maxlen, Tag tag3, ULONG data3)
{
    struct TagItem tags[8];
    struct Gadget *glist = NULL, *ctx, *g;

    tags[0].ti_Tag = GTSL_Min;         tags[0].ti_Data = 1;
    tags[1].ti_Tag = GTSL_Max;         tags[1].ti_Data = 20;
    tags[2].ti_Tag = GTSL_Level;       tags[2].ti_Data = 14;
    tags[3].ti_Tag = fmt ? GTSL_LevelFormat : TAG_IGNORE; tags[3].ti_Data = (ULONG)fmt;
    tags[4].ti_Tag = maxlen ? GTSL_MaxLevelLen : TAG_IGNORE; tags[4].ti_Data = maxlen;
    tags[5].ti_Tag = tag3;             tags[5].ti_Data = data3;
    tags[6].ti_Tag = TAG_END;          tags[6].ti_Data = 0;
    g_ng.ng_GadgetText = (UBYTE *)label;
    g_ng.ng_Flags = ngflags;
    P_SECTION(name);
    ctx = CreateContext(&glist);
    g = ctx ? CreateGadgetA(SLIDER_KIND, ctx, &g_ng, tags) : NULL;
    if (!g)
        probe_s("result = NULL\n");
    else
        dump_glist("", glist);
    FreeGadgets(glist);
    ng_reset();
}

/* the same slider in a window: where do the level's pixels appear?
 * Prints the first and last column (relative to the slider's box at
 * x 100..219) that holds text pixels left of, right of and above it. */
static void px(const char *name, struct Screen *scr, const char *fmt, ULONG maxlen,
               Tag tag3, ULONG data3, Tag tag4, ULONG data4)
{
    struct TagItem tags[8];
    struct Gadget *glist = NULL, *ctx, *g;
    struct Window *w;
    WORD x, y, l0 = 999, l1 = -999, r0 = 999, r1 = -999, a0 = 999, a1 = -999;

    tags[0].ti_Tag = GTSL_Min;         tags[0].ti_Data = 1;
    tags[1].ti_Tag = GTSL_Max;         tags[1].ti_Data = 20;
    tags[2].ti_Tag = GTSL_Level;       tags[2].ti_Data = 14;
    tags[3].ti_Tag = GTSL_LevelFormat; tags[3].ti_Data = (ULONG)fmt;
    tags[4].ti_Tag = GTSL_MaxLevelLen; tags[4].ti_Data = maxlen;
    tags[5].ti_Tag = tag3;             tags[5].ti_Data = data3;
    tags[6].ti_Tag = tag4;             tags[6].ti_Data = data4;
    tags[7].ti_Tag = TAG_END;          tags[7].ti_Data = 0;
    g_ng.ng_GadgetText = NULL;
    g_ng.ng_Flags = 0;
    P_SECTION(name);
    ctx = CreateContext(&glist);
    g = ctx ? CreateGadgetA(SLIDER_KIND, ctx, &g_ng, tags) : NULL;
    w = g ? OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 400, WA_Height, 80,
                           WA_Gadgets, (ULONG)glist, WA_PubScreen, (ULONG)scr,
                           WA_Flags, WFLG_ACTIVATE | WFLG_BORDERLESS, TAG_END) : NULL;
    if (!w) {
        probe_s("no window\n");
    } else {
        GT_RefreshWindow(w, NULL);
        WaitTOF(); WaitTOF();
        for (y = g_ng.ng_TopEdge - 14; y < g_ng.ng_TopEdge + g_ng.ng_Height; y++)
            for (x = 0; x < 400; x++) {
                if (ReadPixel(w->RPort, x, y) != 1)
                    continue;
                if (y < g_ng.ng_TopEdge - 1) { if (x < a0) a0 = x; if (x > a1) a1 = x; }
                else if (x < g_ng.ng_LeftEdge - 2) { if (x < l0) l0 = x; if (x > l1) l1 = x; }
                else if (x > g_ng.ng_LeftEdge + g_ng.ng_Width + 1) { if (x < r0) r0 = x; if (x > r1) r1 = x; }
            }
        probe_s("left: ");  if (l1 < 0) probe_s("none"); else { probe_dec(l0 - g_ng.ng_LeftEdge); probe_s(" .. "); probe_dec(l1 - g_ng.ng_LeftEdge); }
        probe_s("\nright: "); if (r1 < 0) probe_s("none"); else { probe_dec(r0 - g_ng.ng_LeftEdge); probe_s(" .. "); probe_dec(r1 - g_ng.ng_LeftEdge); }
        probe_s("\nabove: "); if (a1 < 0) probe_s("none"); else { probe_dec(a0 - g_ng.ng_LeftEdge); probe_s(" .. "); probe_dec(a1 - g_ng.ng_LeftEdge); }
        probe_ch('\n');
        CloseWindow(w);
    }
    FreeGadgets(glist);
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

    sl("no format", "LPI", PLACETEXT_LEFT, NULL, 0, TAG_IGNORE, 0);
    sl("%ld, maxlen 2", "LPI", PLACETEXT_LEFT, "%ld", 2, TAG_IGNORE, 0);
    sl("%ld, maxlen 5", "LPI", PLACETEXT_LEFT, "%ld", 5, TAG_IGNORE, 0);
    sl("%ld, maxlen 11", "LPI", PLACETEXT_LEFT, "%ld", 11, TAG_IGNORE, 0);
    sl("%2ld, maxlen 2", "LPI", PLACETEXT_LEFT, "%2ld", 2, TAG_IGNORE, 0);
    sl("%2ld, maxlen 11", "LPI", PLACETEXT_LEFT, "%2ld", 11, TAG_IGNORE, 0);
    sl("%ld, no maxlen", "LPI", PLACETEXT_LEFT, "%ld", 0, TAG_IGNORE, 0);
    sl("%ld, maxlen 5, no label", NULL, 0, "%ld", 5, TAG_IGNORE, 0);
    sl("%ld, maxlen 5, label right", "LPI", PLACETEXT_RIGHT, "%ld", 5, TAG_IGNORE, 0);
    sl("%ld, maxlen 5, level right", "LPI", PLACETEXT_LEFT, "%ld", 5, GTSL_LevelPlace, PLACETEXT_RIGHT);
    sl("%ld, maxlen 5, level above", "LPI", PLACETEXT_LEFT, "%ld", 5, GTSL_LevelPlace, PLACETEXT_ABOVE);
    sl("%ld, maxlen 5, label and level left, long label", "Lines per inch", PLACETEXT_LEFT, "%ld", 5, TAG_IGNORE, 0);
    sl("Lines %ld, maxlen 9", NULL, 0, "Lines %ld", 9, TAG_IGNORE, 0);

    px("pixels: %ld, maxlen 2", scr, "%ld", 2, TAG_IGNORE, 0, TAG_IGNORE, 0);
    px("pixels: %ld, maxlen 5", scr, "%ld", 5, TAG_IGNORE, 0, TAG_IGNORE, 0);
    px("pixels: %ld, maxlen 11", scr, "%ld", 11, TAG_IGNORE, 0, TAG_IGNORE, 0);
    px("pixels: %4ld, maxlen 5", scr, "%4ld", 5, TAG_IGNORE, 0, TAG_IGNORE, 0);
    px("pixels: %ld, maxlen 5, right", scr, "%ld", 5, GTSL_LevelPlace, PLACETEXT_RIGHT, TAG_IGNORE, 0);
    px("pixels: %ld, maxlen 5, above", scr, "%ld", 5, GTSL_LevelPlace, PLACETEXT_ABOVE, TAG_IGNORE, 0);
    px("pixels: %ld, maxlen 5, MaxPixelLen 64", scr, "%ld", 5, GTSL_MaxPixelLen, 64, TAG_IGNORE, 0);
    px("pixels: MaxPixelLen 64, GTJ_RIGHT", scr, "%ld", 5, GTSL_MaxPixelLen, 64, GTSL_Justification, GTJ_RIGHT);
    px("pixels: MaxPixelLen 64, GTJ_CENTER", scr, "%ld", 5, GTSL_MaxPixelLen, 64, GTSL_Justification, GTJ_CENTER);

    FreeVisualInfo(g_vi);
    UnlockPubScreen(NULL, scr);
    probe_flush();
    return 0;
}
