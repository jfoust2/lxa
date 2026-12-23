/*
 * Probe: which pixels inside a TEXT_KIND / NUMBER_KIND gadget GadTools
 * clears when it draws the gadget.  The interior is painted with pen 3
 * first; after RefreshGList() (and after GT_SetGadgetAttrs() with a longer
 * then a shorter text) the pen-3 and background pixels are counted per
 * row of the interior.  reqtools draws its requester body text inside an
 * empty bordered TEXT_KIND gadget that Intuition draws after it (Fish
 * QuadraComposer: lxa cleared the box and the text was gone).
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

#define GL 20
#define GT 30
#define GW 120
#define GH 14

static struct Window *w;

static void paint(struct Gadget *g)
{
    SetAPen(w->RPort, 3);
    RectFill(w->RPort, g->LeftEdge, g->TopEdge, g->LeftEdge + g->Width - 1, g->TopEdge + g->Height - 1);
}

static void count(const char *label, struct Gadget *g)
{
    LONG x, y, n3, n0, nother, tot3 = 0;

    probe_s(label); probe_ch('\n');
    for (y = 0; y < g->Height; y++)
    {
        n3 = n0 = nother = 0;
        for (x = 0; x < g->Width; x++)
        {
            LONG p = ReadPixel(w->RPort, g->LeftEdge + x, g->TopEdge + y);
            if (p == 3) n3++; else if (p == 0) n0++; else nother++;
        }
        tot3 += n3;
        probe_s("  row "); probe_dec(y);
        probe_s(": pen3 "); probe_dec(n3);
        probe_s(" pen0 "); probe_dec(n0);
        probe_s(" other "); probe_dec(nother);
        probe_ch('\n');
    }
}

static LONG textpix(struct Gadget *g)
{
    /* pen-1 (text) pixels inside the frame */
    LONG x, y, n = 0;
    for (y = 2; y < g->Height - 2; y++)
        for (x = 3; x < g->Width - 3; x++)
            if (ReadPixel(w->RPort, g->LeftEdge + x, g->TopEdge + y) == 1)
                n++;
    return n;
}

static void first3(const char *label, struct Gadget *g)
{
    /* the columns of the middle row that still have pen 3 */
    LONG x, y = g->Height / 2, run = -1;
    probe_s(label); probe_s(": middle row pen-3 runs");
    for (x = 0; x <= g->Width; x++)
    {
        LONG p = x < g->Width ? ReadPixel(w->RPort, g->LeftEdge + x, g->TopEdge + y) : -1;
        if (p == 3 && run < 0) run = x;
        if (p != 3 && run >= 0) { probe_ch(' '); probe_dec(run); probe_ch('-'); probe_dec(x - 1); run = -1; }
    }
    probe_ch('\n');
}

int main(void)
{
    struct Screen *s;
    APTR vi;
    struct Gadget *glist = NULL, *gad, *g1, *g2, *g3, *g4;
    struct NewGadget ng;
    static struct TextAttr topaz = { (STRPTR)"topaz.font", 8, 0, 0 };

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    GadToolsBase = OpenLibrary("gadtools.library", 37);
    if (!IntuitionBase || !GfxBase || !GadToolsBase) return 20;
    s = LockPubScreen(NULL);
    vi = GetVisualInfo(s, TAG_END);
    gad = CreateContext(&glist);

    ng.ng_LeftEdge = GL; ng.ng_TopEdge = GT; ng.ng_Width = GW; ng.ng_Height = GH;
    ng.ng_GadgetText = NULL; ng.ng_TextAttr = &topaz; ng.ng_GadgetID = 1;
    ng.ng_Flags = 0; ng.ng_VisualInfo = vi; ng.ng_UserData = NULL;
    g1 = gad = CreateGadget(TEXT_KIND, gad, &ng, GTTX_Border, TRUE, TAG_END);
    ng.ng_TopEdge += 20; ng.ng_GadgetID = 2;
    g2 = gad = CreateGadget(TEXT_KIND, gad, &ng, GTTX_Border, TRUE, GTTX_Text, (ULONG)"Hi", TAG_END);
    ng.ng_TopEdge += 20; ng.ng_GadgetID = 3;
    g3 = gad = CreateGadget(TEXT_KIND, gad, &ng, GTTX_Text, (ULONG)"Hi", TAG_END);
    ng.ng_TopEdge += 20; ng.ng_GadgetID = 4;
    g4 = gad = CreateGadget(NUMBER_KIND, gad, &ng, GTNM_Border, TRUE, GTNM_Number, 7, TAG_END);
    if (!gad) return 20;

    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 12, WA_Width, 200, WA_Height, 130,
                       WA_Gadgets, (ULONG)glist, WA_IDCMP, 0, WA_PubScreen, (ULONG)s, TAG_DONE);
    if (!w) return 20;
    GT_RefreshWindow(w, NULL);
    Delay(5);

    paint(g1); RefreshGList(g1, w, NULL, 1);
    count("bordered, no text, after RefreshGList", g1);
    paint(g2); RefreshGList(g2, w, NULL, 1);
    first3("bordered, \"Hi\", after RefreshGList", g2);
    paint(g3); RefreshGList(g3, w, NULL, 1);
    first3("no border, \"Hi\", after RefreshGList", g3);
    paint(g4); RefreshGList(g4, w, NULL, 1);
    first3("bordered NUMBER 7, after RefreshGList", g4);

    paint(g2);
    GT_SetGadgetAttrs(g2, w, NULL, GTTX_Text, (ULONG)"Hello world", TAG_END);
    first3("bordered, GT_SetGadgetAttrs \"Hello world\"", g2);
    GT_SetGadgetAttrs(g2, w, NULL, GTTX_Text, (ULONG)"x", TAG_END);
    first3("bordered, then \"x\"", g2);
    paint(g3);
    GT_SetGadgetAttrs(g3, w, NULL, GTTX_Text, (ULONG)"x", TAG_END);
    first3("no border, GT_SetGadgetAttrs \"x\"", g3);
    paint(g1);
    GT_SetGadgetAttrs(g1, w, NULL, GTTX_Text, (ULONG)"", TAG_END);
    first3("bordered empty, GT_SetGadgetAttrs \"\"", g1);

    CloseWindow(w);
    FreeGadgets(glist);

    /* a SIMPLE_REFRESH window: covered, uncovered, then GT_BeginRefresh */
    glist = NULL;
    gad = CreateContext(&glist);
    ng.ng_TopEdge = GT; ng.ng_GadgetID = 5;
    g1 = gad = CreateGadget(TEXT_KIND, gad, &ng, GTTX_Border, TRUE, GTTX_Text, (ULONG)"Damage", TAG_END);
    if (!gad) return 20;
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 12, WA_Width, 200, WA_Height, 80,
                       WA_Gadgets, (ULONG)glist, WA_IDCMP, IDCMP_REFRESHWINDOW,
                       WA_SimpleRefresh, TRUE, WA_PubScreen, (ULONG)s, TAG_DONE);
    if (!w) return 20;
    {
        struct Window *cover;
        struct IntuiMessage *im;
        LONG before, after_uncover, after_refresh, msgs = 0;

        Delay(5);
        while ((im = GT_GetIMsg(w->UserPort)) != NULL) GT_ReplyIMsg(im);
        GT_BeginRefresh(w); GT_EndRefresh(w, TRUE);
        GT_RefreshWindow(w, NULL);
        before = textpix(g1);
        cover = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 12, WA_Width, 200, WA_Height, 80,
                               WA_PubScreen, (ULONG)s, TAG_DONE);
        Delay(5);
        if (cover) CloseWindow(cover);
        Delay(5);
        after_uncover = textpix(g1);
        while ((im = GT_GetIMsg(w->UserPort)) != NULL)
        {
            if (im->Class == IDCMP_REFRESHWINDOW) msgs++;
            GT_ReplyIMsg(im);
        }
        GT_BeginRefresh(w);
        GT_EndRefresh(w, TRUE);
        after_refresh = textpix(g1);
        probe_s("simple refresh: text pixels before cover "); probe_dec(before > 0);
        probe_s(", after uncover "); probe_dec(after_uncover == before ? 1 : after_uncover == 0 ? 0 : -1);
        probe_s(", REFRESHWINDOW "); probe_dec(msgs > 0);
        probe_s(", after GT_BeginRefresh/GT_EndRefresh ");
        probe_dec(after_refresh == before ? 1 : after_refresh == 0 ? 0 : -1);
        probe_ch('\n');
    }
    CloseWindow(w);
    FreeGadgets(glist);
    FreeVisualInfo(vi);
    UnlockPubScreen(NULL, s);
    CloseLibrary(GadToolsBase);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
