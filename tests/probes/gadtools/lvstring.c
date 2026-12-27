/*
 * Probe: a LISTVIEW_KIND gadget whose GTLV_ShowSelected is a STRING_KIND
 * gadget.  GadToolsBox' demo (Fish 731, Oberon/AllInOneTest) has a 284x40
 * listview at y 164 with its string gadget created at y 205: 3.1 leaves the
 * string gadget there and keeps the list frame 40 rows high.  Dumps both
 * gadget lists for several listview heights and string positions.
 */
#include "gtprobe.h"

static void one(const char *name, WORD lh, WORD sx, WORD sy, WORD sw, WORD sh, ULONG showsel_null)
{
    struct Gadget *glist = NULL, *ctx, *sg = NULL, *lv;

    P_SECTION(name);
    ctx = CreateContext(&glist);
    if (!ctx)
        return;
    if (!showsel_null) {
        g_ng.ng_LeftEdge = sx; g_ng.ng_TopEdge = sy; g_ng.ng_Width = sw; g_ng.ng_Height = sh;
        g_ng.ng_GadgetText = NULL; g_ng.ng_GadgetID = 8;
        sg = CreateGadget(STRING_KIND, ctx, &g_ng, GTST_MaxChars, 40, TAG_END);
    }
    g_ng.ng_LeftEdge = 100; g_ng.ng_TopEdge = 40; g_ng.ng_Width = 200; g_ng.ng_Height = lh;
    g_ng.ng_GadgetText = NULL; g_ng.ng_GadgetID = 7;
    lv = CreateGadget(LISTVIEW_KIND, sg ? sg : ctx, &g_ng, GTLV_Labels, (ULONG)&lv_list,
                      GTLV_ShowSelected, (ULONG)sg, GTLV_Selected, 1, TAG_END);
    if (!showsel_null)
        P_NULL("string", sg);
    if (!lv)
        probe_s("result = NULL\n");
    else
        dump_glist("", glist);
    FreeGadgets(glist);
    ng_reset();
}

/* the string gadget's own text once a listview shows its selection there
 * (Fish 563 Kpri: "Welcome to the machine ..." never appears on 3.1) */
static void text(const char *name, Tag tag, ULONG data, BOOL empty)
{
    static struct List none;
    struct Gadget *glist = NULL, *ctx, *sg, *lv;

    none.lh_Head = (struct Node *)&none.lh_Tail;
    none.lh_Tail = NULL;
    none.lh_TailPred = (struct Node *)&none.lh_Head;
    P_SECTION(name);
    ctx = CreateContext(&glist);
    g_ng.ng_LeftEdge = 100; g_ng.ng_TopEdge = 100; g_ng.ng_Width = 200; g_ng.ng_Height = 14;
    g_ng.ng_GadgetText = NULL; g_ng.ng_GadgetID = 8;
    sg = CreateGadget(STRING_KIND, ctx, &g_ng, GTST_MaxChars, 40, GTST_String, (ULONG)"own", TAG_END);
    g_ng.ng_TopEdge = 40; g_ng.ng_Height = 50; g_ng.ng_GadgetID = 7;
    lv = sg ? CreateGadget(LISTVIEW_KIND, sg, &g_ng, GTLV_Labels, (ULONG)(empty ? &none : &lv_list),
                           GTLV_ShowSelected, (ULONG)sg, tag, data, TAG_END) : NULL;
    if (lv) {
        struct StringInfo *si = (struct StringInfo *)sg->SpecialInfo;
        probe_ch('"'); probe_s((char *)si->Buffer); probe_s("\" num "); probe_dec(si->NumChars);
        probe_s(" pos "); probe_dec(si->BufferPos); probe_ch('\n');
    }
    FreeGadgets(glist);
    ng_reset();
}

int main(void)
{
    static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct Screen *scr;
    int i;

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
    lv_list.lh_Head = (struct Node *)&lv_list.lh_Tail;
    lv_list.lh_Tail = NULL;
    lv_list.lh_TailPred = (struct Node *)&lv_list.lh_Head;
    for (i = 0; i < 5; i++) {
        lv_nodes[i].ln_Name = (char *)lv_names[i];
        AddTail(&lv_list, &lv_nodes[i]);
    }
    ng_reset();

    one("height 40, ShowSelected NULL", 40, 0, 0, 0, 0, 1);
    one("height 40, string 200x14 just below (y 81)", 40, 100, 81, 200, 14, 0);
    one("height 40, string 200x14 elsewhere (300,10)", 40, 300, 10, 200, 14, 0);
    one("height 40, string 120x12 at (20,150)", 40, 20, 150, 120, 12, 0);
    one("height 44, string 200x14 at y 85", 44, 100, 85, 200, 14, 0);
    one("height 52, string 200x14 at y 93", 52, 100, 93, 200, 14, 0);
    one("height 60, string 200x14 at y 101", 60, 100, 101, 200, 14, 0);
    one("height 61, string 200x14 at y 102", 61, 100, 102, 200, 14, 0);
    one("height 66, string 200x20 at y 110", 66, 100, 110, 200, 20, 0);
    one("height 30, string 200x14 at y 71", 30, 100, 71, 200, 14, 0);
    one("height 20, string 200x14 at y 61", 20, 100, 61, 200, 14, 0);
    one("height 40, string 200x12 just below (y 81)", 40, 100, 81, 200, 12, 0);
    one("height 40, string 200x13 just below (y 81)", 40, 100, 81, 200, 13, 0);
    one("height 40, string 200x12 at y 60", 40, 100, 60, 200, 12, 0);
    one("height 40, string 120x14 at (20,150)", 40, 20, 150, 120, 14, 0);
    one("height 48, string 200x12 at y 89", 48, 100, 89, 200, 12, 0);
    one("height 36, string 200x12 at y 77", 36, 100, 77, 200, 12, 0);
    one("height 28, string 200x12 at y 69", 28, 100, 69, 200, 12, 0);
    one("height 26, string 200x12 at y 67", 26, 100, 67, 200, 12, 0);
    /* which string gadgets does the listview refuse? */
    one("height 40, string 120x14 just below", 40, 100, 81, 120, 14, 0);
    one("height 40, string 199x14 just below", 40, 100, 81, 199, 14, 0);
    one("height 40, string 201x14 just below", 40, 100, 81, 201, 14, 0);
    one("height 40, string 260x14 just below", 40, 100, 81, 260, 14, 0);
    one("height 40, string 200x14 at (20,150)", 40, 20, 150, 200, 14, 0);
    one("height 40, string 200x14 at (101,81)", 40, 101, 81, 200, 14, 0);

    text("own text, nothing selected", TAG_IGNORE, 0, FALSE);
    text("own text, Selected ~0", GTLV_Selected, ~0, FALSE);
    text("own text, Selected 1", GTLV_Selected, 1, FALSE);
    text("own text, Selected 9", GTLV_Selected, 9, FALSE);
    text("own text, empty list", TAG_IGNORE, 0, TRUE);
    FreeVisualInfo(g_vi);
    UnlockPubScreen(NULL, scr);
    probe_flush();
    return 0;
}
