/*
 * Probe: what GT_RefreshWindow() draws.  One gadget of each kind, one per
 * 15 pixel band of the window.  The window's interior is painted with pen
 * 3, then GT_RefreshWindow() is called and the pixels that are no longer
 * pen 3 are counted per band; the same again for RefreshGList() of the
 * whole list.  Fish 890 SltChr prints its 256 characters with PrintIText()
 * over a grid of empty buttons and then calls GT_RefreshWindow(): on 3.1
 * the characters stay.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <libraries/gadtools.h>
#include <graphics/rastport.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/gadtools_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;
struct Library *GadToolsBase;

#define BAND 15
#define NKIND 13
#define WW 400

static struct Window *w;
static const char *names[NKIND] = {
    "button", "checkbox", "integer", "string", "listview", "mx", "cycle",
    "palette", "scroller", "slider", "text", "number", "text no border"
};
static WORD tops[NKIND + 1];

static void paint(void)
{
    SetAPen(w->RPort, 3);
    SetDrMd(w->RPort, JAM1);
    RectFill(w->RPort, w->BorderLeft, w->BorderTop, w->Width - w->BorderRight - 1,
             w->Height - w->BorderBottom - 1);
}

static void bands(const char *what)
{
    WORD k, x, y;

    P_SECTION(what);
    for (k = 0; k < NKIND; k++)
    {
        LONG n = 0;

        for (y = tops[k]; y < tops[k + 1]; y++)
            for (x = w->BorderLeft; x < w->Width - w->BorderRight; x++)
                if (ReadPixel(w->RPort, x, y) != 3)
                    n++;
        probe_s(names[k]); probe_s(": "); probe_dec(n); probe_ch('\n');
    }
}

int main(void)
{
    struct Screen *s;
    APTR vi;
    struct Gadget *glist = NULL, *gad;
    struct NewGadget ng;
    static struct TextAttr topaz = { (STRPTR)"topaz.font", 8, 0, 0 };
    static STRPTR labels[] = { (STRPTR)"One", (STRPTR)"Two", NULL };
    static struct List lvlist;
    static struct Node n1, n2;
    WORD k, y;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    GadToolsBase = OpenLibrary("gadtools.library", 37);
    if (!IntuitionBase || !GfxBase || !GadToolsBase) return 20;
    s = LockPubScreen(NULL);
    vi = GetVisualInfo(s, TAG_END);
    gad = CreateContext(&glist);

    lvlist.lh_Head = (struct Node *)&lvlist.lh_Tail; lvlist.lh_Tail = NULL;
    lvlist.lh_TailPred = (struct Node *)&lvlist.lh_Head;
    n1.ln_Name = "first"; n2.ln_Name = "second";
    AddTail(&lvlist, &n1); AddTail(&lvlist, &n2);

    y = s->WBorTop + s->Font->ta_YSize + 1 + 2;
    for (k = 0; k <= NKIND; k++)
        tops[k] = y + k * BAND;
    tops[5] = tops[4] + 2 * BAND;           /* the listview and mx get two bands */
    for (k = 6; k <= NKIND; k++)
        tops[k] = tops[k - 1] + (k == 6 ? 2 * BAND : BAND);

    ng.ng_LeftEdge = 120; ng.ng_Width = 120; ng.ng_Height = 12;
    ng.ng_TextAttr = &topaz; ng.ng_Flags = 0; ng.ng_VisualInfo = vi; ng.ng_UserData = NULL;

#define NEXT(k, label) ng.ng_TopEdge = tops[k] + 1; ng.ng_GadgetID = k + 1; ng.ng_GadgetText = (UBYTE *)label
    NEXT(0, "");
    gad = CreateGadget(BUTTON_KIND, gad, &ng, TAG_END);
    NEXT(1, "Check");
    gad = CreateGadget(CHECKBOX_KIND, gad, &ng, GTCB_Checked, TRUE, TAG_END);
    NEXT(2, "Int");
    gad = CreateGadget(INTEGER_KIND, gad, &ng, GTIN_Number, 42, TAG_END);
    NEXT(3, "Str");
    gad = CreateGadget(STRING_KIND, gad, &ng, GTST_String, (ULONG)"abc", TAG_END);
    NEXT(4, "List"); ng.ng_Height = 28;
    gad = CreateGadget(LISTVIEW_KIND, gad, &ng, GTLV_Labels, (ULONG)&lvlist, TAG_END);
    ng.ng_Height = 12;
    NEXT(5, "Mx");
    gad = CreateGadget(MX_KIND, gad, &ng, GTMX_Labels, (ULONG)labels, TAG_END);
    NEXT(6, "Cycle");
    gad = CreateGadget(CYCLE_KIND, gad, &ng, GTCY_Labels, (ULONG)labels, TAG_END);
    NEXT(7, "Pal");
    gad = CreateGadget(PALETTE_KIND, gad, &ng, GTPA_Depth, 2, TAG_END);
    NEXT(8, "Scr");
    gad = CreateGadget(SCROLLER_KIND, gad, &ng, GTSC_Total, 10, GTSC_Visible, 2, GTSC_Arrows, 16, TAG_END);
    NEXT(9, "Sli");
    gad = CreateGadget(SLIDER_KIND, gad, &ng, GTSL_Max, 10, GTSL_Level, 3, GTSL_LevelFormat, (ULONG)"%2ld",
                       GTSL_MaxLevelLen, 2, TAG_END);
    NEXT(10, "Text");
    gad = CreateGadget(TEXT_KIND, gad, &ng, GTTX_Border, TRUE, GTTX_Text, (ULONG)"Hi", TAG_END);
    NEXT(11, "Num");
    gad = CreateGadget(NUMBER_KIND, gad, &ng, GTNM_Border, TRUE, GTNM_Number, 7, TAG_END);
    NEXT(12, "Plain");
    gad = CreateGadget(TEXT_KIND, gad, &ng, GTTX_Text, (ULONG)"Hi", TAG_END);
    if (!gad) return 20;

    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 0, WA_Width, WW, WA_Height, tops[NKIND] + 6,
                       WA_Gadgets, (ULONG)glist, WA_IDCMP, 0, WA_PubScreen, (ULONG)s,
                       WA_DragBar, TRUE, WA_Title, (ULONG)"refreshwin", TAG_DONE);
    if (!w) return 20;
    Delay(5);

    paint();
    bands("drawn when the window opened (before GT_RefreshWindow), then painted over");
    GT_RefreshWindow(w, NULL);
    bands("first GT_RefreshWindow");
    paint();
    GT_RefreshWindow(w, NULL);
    bands("second GT_RefreshWindow");
    paint();
    RefreshGList(glist, w, NULL, -1);
    bands("RefreshGList of the whole list");
    paint();
    RefreshGadgets(w->FirstGadget, w, NULL);
    bands("RefreshGadgets from the window's first gadget");
    paint();
    GT_BeginRefresh(w);
    GT_EndRefresh(w, TRUE);
    bands("GT_BeginRefresh/GT_EndRefresh without damage");

    CloseWindow(w);
    FreeGadgets(glist);
    FreeVisualInfo(vi);
    UnlockPubScreen(NULL, s);
    CloseLibrary(GadToolsBase);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
