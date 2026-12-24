/*
 * Probe: a GadTools string gadget whose buffer the program changes itself
 * and then shows with RemoveGList()/AddGList()/RefreshGList(), enabled and
 * disabled.  MiserPrint (Fish 928) fills its disabled "Port" string gadget
 * that way: 3.1 shows the new text ghosted.  Prints how many text pixels the
 * gadget shows after each step, and the StringInfo counters.
 */
#include "gtprobe.h"
#include <string.h>

static struct Window *win;

static void show(const char *label, struct Gadget *g)
{
    struct StringInfo *si = (struct StringInfo *)g->SpecialInfo;
    WORD x, y, n = 0, bg = 0;

    for (y = 0; y < g->Height; y++)
        for (x = 0; x < g->Width; x++) {
            LONG p = ReadPixel(win->RPort, g->LeftEdge + x, g->TopEdge + y);
            if (p == 1) n++;
            else if (p == 0) bg++;
        }
    probe_s(label);
    probe_s(": pen 1 pixels "); probe_dec(n);
    probe_s(", pen 0 pixels "); probe_dec(bg);
    probe_s(", NumChars "); probe_dec(si->NumChars);
    probe_s(" BufferPos "); probe_dec(si->BufferPos);
    probe_s(" DispPos "); probe_dec(si->DispPos);
    probe_s(" DispCount "); probe_dec(si->DispCount);
    probe_ch('\n');
}

/* the left 40 columns of the NewGadget box, one character per pixel pen */
static void rows(void)
{
    WORD x, y;

    for (y = 0; y < 14; y++) {
        for (x = 0; x < 40; x++)
            probe_ch((char)('0' + ReadPixel(win->RPort, 20 + x, 20 + y)));
        probe_ch('\n');
    }
}

static void run(const char *name, ULONG disabled, BOOL set_counts)
{
    struct Gadget *glist = NULL, *ctx, *g;
    struct StringInfo *si;
    UWORD pos;

    P_SECTION(name);
    g_ng.ng_LeftEdge = 20; g_ng.ng_TopEdge = 20; g_ng.ng_Width = 200; g_ng.ng_Height = 14;
    g_ng.ng_GadgetText = NULL; g_ng.ng_Flags = 0;
    ctx = CreateContext(&glist);
    g = CreateGadget(STRING_KIND, ctx, &g_ng, GTST_MaxChars, 60, GTST_String, (ULONG)"abc",
                     GA_Disabled, disabled, TAG_END);
    if (!g)
        return;
    AddGList(win, glist, -1, -1, NULL);
    RefreshGList(glist, win, NULL, -1);
    GT_RefreshWindow(win, NULL);
    show("created with abc", g);
    if (disabled)
        rows();
    si = (struct StringInfo *)g->SpecialInfo;

    pos = RemoveGList(win, g, 1);
    strcpy((char *)si->Buffer, "ram:MiserPrint_out");
    if (set_counts)
        si->NumChars = 18;
    AddGList(win, g, pos, 1, NULL);
    RefreshGList(g, win, NULL, 1);
    show("buffer changed, Remove/Add/RefreshGList", g);

    pos = RemoveGList(win, g, 1);
    strcpy((char *)si->Buffer, "x");
    if (set_counts)
        si->NumChars = 1;
    AddGList(win, g, pos, 1, NULL);
    RefreshGList(g, win, NULL, 1);
    show("buffer changed to x", g);

    strcpy((char *)si->Buffer, "direct");
    RefreshGList(g, win, NULL, 1);
    show("buffer changed in place, RefreshGList", g);

    GT_SetGadgetAttrs(g, win, NULL, GTST_String, (ULONG)"set by attrs", TAG_END);
    show("GTST_String", g);
    GT_SetGadgetAttrs(g, win, NULL, GA_Disabled, !disabled, TAG_END);
    show("GA_Disabled toggled", g);

    RemoveGList(win, glist, -1);
    FreeGadgets(glist);
    SetAPen(win->RPort, 0);
    RectFill(win->RPort, 0, 0, win->Width - 1, win->Height - 1);
    ng_reset();
}

/* Where the ghosting dots of a disabled gadget are: for each row of the
 * NewGadget box the RastPort column (mod 4) of the dots, '-' for a row
 * without dots.  The dots are looked for in 12 columns near the right end,
 * where there is no text. */
static void ghost_case(const char *name, ULONG kind, WORD top, WORD height)
{
    struct Gadget *glist = NULL, *ctx, *g;
    WORD x, y;

    g_ng.ng_LeftEdge = 20; g_ng.ng_TopEdge = top; g_ng.ng_Width = 100; g_ng.ng_Height = height;
    g_ng.ng_GadgetText = NULL; g_ng.ng_Flags = 0;
    ctx = CreateContext(&glist);
    g = CreateGadget(kind, ctx, &g_ng, GA_Disabled, TRUE, TAG_END);
    if (!g)
        return;
    AddGList(win, glist, -1, -1, NULL);
    RefreshGList(glist, win, NULL, -1);
    GT_RefreshWindow(win, NULL);
    probe_s(name); probe_s(" top "); probe_dec(top); probe_s(" height "); probe_dec(height); probe_s(": ");
    for (y = 0; y < height; y++) {
        char c = '-';
        for (x = 80; x < 92; x++)
            if (ReadPixel(win->RPort, 20 + x, top + y) == 1 &&
                ReadPixel(win->RPort, 20 + x + 1, top + y) != 1 &&
                ReadPixel(win->RPort, 20 + x - 1, top + y) != 1) {
                c = (char)('0' + ((20 + x) & 3));
                break;
            }
        probe_ch(c);
    }
    probe_ch('\n');
    RemoveGList(win, glist, -1);
    FreeGadgets(glist);
    SetAPen(win->RPort, 0);
    RectFill(win->RPort, 0, 0, win->Width - 1, win->Height - 1);
    ng_reset();
}

static void ghost_all(void)
{
    WORD top, h;

    P_SECTION("ghosting dots of disabled gadgets");
    for (top = 20; top <= 21; top++)
        for (h = 12; h <= 15; h++) {
            ghost_case("button", BUTTON_KIND, top, h);
            ghost_case("string", STRING_KIND, top, h);
            ghost_case("integer", INTEGER_KIND, top, h);
            ghost_case("checkbox", CHECKBOX_KIND, top, h);
            ghost_case("cycle", CYCLE_KIND, top, h);
        }
}

/* The program sets BufferPos and DispPos itself (MiserPrint sets both to
 * the length of the new text): what does a refresh show, and what do the
 * counters hold afterwards?  "ink" is the column range of the text pixels
 * relative to the gadget. */
static void scroll_case(struct Gadget *g, const char *text, WORD bufpos, WORD disppos)
{
    struct StringInfo *si = (struct StringInfo *)g->SpecialInfo;
    UWORD pos = RemoveGList(win, g, 1);
    WORD x, y, x0 = -1, x1 = -1;

    strcpy((char *)si->Buffer, text);
    si->BufferPos = bufpos;
    si->DispPos = disppos;
    AddGList(win, g, pos, 1, NULL);
    RefreshGList(g, win, NULL, 1);
    for (x = 0; x < g->Width; x++)
        for (y = 0; y < g->Height; y++)
            if (ReadPixel(win->RPort, g->LeftEdge + x, g->TopEdge + y) == 1) {
                if (x0 < 0) x0 = x;
                x1 = x;
            }
    probe_s("len "); probe_dec(strlen(text));
    probe_s(" BufferPos "); probe_dec(bufpos); probe_s(" DispPos "); probe_dec(disppos);
    probe_s(" -> NumChars "); probe_dec(si->NumChars);
    probe_s(" BufferPos "); probe_dec(si->BufferPos);
    probe_s(" DispPos "); probe_dec(si->DispPos);
    probe_s(" DispCount "); probe_dec(si->DispCount);
    probe_s(" ink "); probe_dec(x0); probe_s(".."); probe_dec(x1);
    probe_ch('\n');
}

static UBYTE plain_buf[80], plain_undo[80];
static struct StringInfo plain_si = { plain_buf, plain_undo, 0, 80 };
static struct Gadget plain_gad = { NULL, 20, 40, 100, 8, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_STRGADGET,
                                   NULL, NULL, NULL, 0, (APTR)&plain_si, 99, NULL };

static void scroll_all(const char *name, struct Gadget *g)
{
    static const char *s18 = "ram:MiserPrint_out";            /* fits in 100 pixels?  no: 144 */
    static const char *s8 = "12345678";
    static const char *s30 = "abcdefghijklmnopqrstuvwxyz0123";

    P_SECTION(name);
    probe_s("gadget width "); probe_dec(g->Width); probe_ch('\n');
    scroll_case(g, s8, 0, 0);
    scroll_case(g, s8, 8, 8);
    scroll_case(g, s8, 8, 0);
    scroll_case(g, s8, 0, 8);
    scroll_case(g, s8, 4, 6);
    scroll_case(g, s8, 20, 20);
    scroll_case(g, s8, 0, 3);
    scroll_case(g, s18, 0, 0);
    scroll_case(g, s18, 18, 18);
    scroll_case(g, s18, 18, 0);
    scroll_case(g, s18, 0, 18);
    scroll_case(g, s18, 5, 10);
    scroll_case(g, s18, 10, 5);
    scroll_case(g, s18, 0, 4);
    scroll_case(g, s30, 30, 30);
    scroll_case(g, s30, 0, 30);
    scroll_case(g, s30, 15, 0);
    scroll_case(g, s30, 15, 20);
    scroll_case(g, s30, 29, 3);
    scroll_case(g, "", 0, 0);
    scroll_case(g, "", 5, 5);
}

static void scroll_run(void)
{
    struct Gadget *glist = NULL, *ctx, *g;

    g_ng.ng_LeftEdge = 20; g_ng.ng_TopEdge = 20; g_ng.ng_Width = 112; g_ng.ng_Height = 14;
    g_ng.ng_GadgetText = NULL; g_ng.ng_Flags = 0;
    ctx = CreateContext(&glist);
    g = CreateGadget(STRING_KIND, ctx, &g_ng, GTST_MaxChars, 60, TAG_END);
    if (!g)
        return;
    AddGList(win, glist, -1, -1, NULL);
    RefreshGList(glist, win, NULL, -1);
    GT_RefreshWindow(win, NULL);
    scroll_all("GadTools string gadget, program sets the positions", g);
    RemoveGList(win, glist, -1);
    FreeGadgets(glist);
    SetAPen(win->RPort, 0);
    RectFill(win->RPort, 0, 0, win->Width - 1, win->Height - 1);

    AddGList(win, &plain_gad, -1, 1, NULL);
    RefreshGList(&plain_gad, win, NULL, 1);
    scroll_all("plain Intuition string gadget", &plain_gad);
    RemoveGList(win, &plain_gad, 1);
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
    win = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 12, WA_Width, 300, WA_Height, 60,
                         WA_PubScreen, (ULONG)scr, WA_Flags, WFLG_BORDERLESS, TAG_END);
    if (!win)
        return 20;

    run("enabled", FALSE, FALSE);
    run("disabled", TRUE, FALSE);
    run("enabled, program sets NumChars", FALSE, TRUE);
    run("disabled, program sets NumChars", TRUE, TRUE);

    scroll_run();
    ghost_all();
    {
        struct Gadget *glist = NULL, *ctx, *g;
        struct StringInfo *si;

        P_SECTION("integer gadget");
        g_ng.ng_LeftEdge = 20; g_ng.ng_TopEdge = 20; g_ng.ng_Width = 112; g_ng.ng_Height = 14;
        g_ng.ng_GadgetText = NULL; g_ng.ng_Flags = 0;
        ctx = CreateContext(&glist);
        g = CreateGadget(INTEGER_KIND, ctx, &g_ng, GTIN_MaxChars, 8, GTIN_Number, 42, TAG_END);
        if (g) {
            AddGList(win, glist, -1, -1, NULL);
            RefreshGList(glist, win, NULL, -1);
            GT_RefreshWindow(win, NULL);
            show("created with 42", g);
            GT_SetGadgetAttrs(g, win, NULL, GTIN_Number, 12345, TAG_END);
            show("GTIN_Number 12345", g);
            si = (struct StringInfo *)g->SpecialInfo;
            probe_s("LongInt "); probe_dec(si->LongInt); probe_ch('\n');
            RemoveGList(win, glist, -1);
        }
        FreeGadgets(glist);
        ng_reset();
    }

    CloseWindow(win);
    /* the same dots in windows at other positions: are they placed by
     * RastPort or by screen coordinates? */
    {
        static const WORD pos[][2] = { { 2, 12 }, { 0, 13 }, { 2, 13 }, { 1, 12 }, { 3, 13 } };
        WORD i;

        P_SECTION("ghosting dots by window position");
        for (i = 0; i < 5; i++) {
            win = OpenWindowTags(NULL, WA_Left, pos[i][0], WA_Top, pos[i][1], WA_Width, 300, WA_Height, 60,
                                 WA_PubScreen, (ULONG)scr, WA_Flags, WFLG_BORDERLESS, TAG_END);
            if (!win)
                continue;
            probe_s("window at "); probe_dec(win->LeftEdge); probe_ch(','); probe_dec(win->TopEdge); probe_s(": ");
            ghost_case("button", BUTTON_KIND, 20, 12);
            CloseWindow(win);
        }
    }
    FreeVisualInfo(g_vi);
    UnlockPubScreen(NULL, scr);
    probe_flush();
    return 0;
}
