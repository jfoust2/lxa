/*
 * Probe: a GIMMEZEROZERO window moved, sized and brought to the front and
 * the back: both layers go along and the border stays complete.
 */
#include "../probe.h"
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/modeid.h>
#include <graphics/layers.h>
#include <graphics/clip.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <inline/intuition.h>
#include <inline/graphics.h>

struct Library *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;
static struct Screen *s;
static struct Window *g, *o;

static void box(const char *n, struct Layer *l)
{
    probe_s(n); probe_dec(l->bounds.MinX); probe_ch(','); probe_dec(l->bounds.MinY);
    probe_ch('-'); probe_dec(l->bounds.MaxX); probe_ch(','); probe_dec(l->bounds.MaxY);
}

static void show(const char *what)
{
    struct RastPort rp;
    struct Layer *l;
    struct IntuiMessage *m;
    int x, y;

    Delay(10);
    probe_s(what); box(": border ", g->BorderRPort->Layer); box(" contents ", g->WLayer);
    probe_s(g->WLayer->Flags & LAYERREFRESH ? " damaged" : " whole");
    probe_s("\n  layers, front to back:");
    for (l = s->LayerInfo.top_layer; l; l = l->back)
        probe_s(l == g->WLayer ? " contents" : l == g->BorderRPort->Layer ? " border" : o && l == o->WLayer ? " other" : l == s->BarLayer ? " bar" : " ?");
    probe_s("\n  messages:");
    while ((m = (struct IntuiMessage *)GetMsg(g->UserPort))) { probe_ch(' '); probe_hex(m->Class, 8); ReplyMsg((struct Message *)m); }
    InitRastPort(&rp); rp.BitMap = s->RastPort.BitMap;
    for (y = 20; y < 110; y += 5)
    {
        probe_s("\n  ");
        for (x = 1; x < 320; x += 5) probe_dec(ReadPixel(&rp, x, y));
    }
    probe_ch('\n');
}

static void run(const char *what, ULONG refresh)
{
    P_SECTION(what);
    g = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 150, WA_Height, 50, WA_MaxWidth, 300, WA_MaxHeight, 180, WA_MinWidth, 40, WA_MinHeight, 30,
                       WA_Flags, WFLG_GIMMEZEROZERO | WFLG_DRAGBAR | WFLG_SIZEGADGET | WFLG_CLOSEGADGET | WFLG_DEPTHGADGET | refresh,
                       WA_IDCMP, IDCMP_NEWSIZE | IDCMP_REFRESHWINDOW | IDCMP_CHANGEWINDOW, WA_CustomScreen, (ULONG)s, TAG_DONE);
    o = OpenWindowTags(NULL, WA_Left, 100, WA_Top, 40, WA_Width, 120, WA_Height, 50, WA_Flags, WFLG_BORDERLESS, WA_CustomScreen, (ULONG)s, TAG_DONE);
    if (!g || !o) return;
    SetRast(g->RPort, 3); SetRast(o->RPort, 2);
    show("opened");
    WindowToFront(g); show("to front");
    WindowToBack(g); show("to back");
    MoveWindowInFrontOf(g, o); show("in front of the other");
    MoveWindow(g, 30, 10); show("moved");
    SizeWindow(g, 20, 15); show("bigger");
    SizeWindow(g, -40, -10); show("smaller");
    MoveWindow(g, -40, 5); show("moved back");
    CloseWindow(o); o = NULL; show("other closed");
    o = OpenWindowTags(NULL, WA_Left, 100, WA_Top, 30, WA_Width, 120, WA_Height, 50, WA_Flags, WFLG_BORDERLESS, WA_CustomScreen, (ULONG)s, TAG_DONE);
    SetRast(o->RPort, 2); show("covered");
    CloseWindow(o); o = NULL; show("uncovered");
    CloseWindow(g);
}

int main(void)
{
    static UWORD pens[] = { ~0 };
    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    if (!IntuitionBase || !GfxBase || !(s = OpenScreenTags(NULL, SA_Depth, 2, SA_Width, 640, SA_Height, 200, SA_DisplayID, HIRES_KEY, SA_Pens, (ULONG)pens, TAG_DONE))) return 0;
    run("smart refresh", WFLG_SMART_REFRESH);
    run("simple refresh", WFLG_SIMPLE_REFRESH);
    CloseScreen(s);
    CloseLibrary((struct Library *)GfxBase); CloseLibrary(IntuitionBase);
    return 0;
}
