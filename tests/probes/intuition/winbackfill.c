/*
 * Probe (Phase 256, WA_BackFill): which hook calls a window makes when it is
 * opened, covered, moved, sized and refreshed, and what it then shows.
 * Aladdin 4D 5 draws its backdrop picture this way.
 */
#include "../probe.h"
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/modeid.h>
#include <graphics/layers.h>
#include <utility/hooks.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/layers_protos.h>
#include <inline/intuition.h>
#include <inline/graphics.h>
#include <inline/layers.h>

struct Library *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;
struct Library *LayersBase = NULL;

struct BackFillMsg { struct Layer *Layer; struct Rectangle Bounds; LONG OffsetX, OffsetY; };
static struct { struct Layer *l; struct Rectangle b; LONG ox, oy; } calls[40];
static int ncalls;

static ULONG __saveds func(register struct Hook *h __asm("a0"), register struct RastPort *rp __asm("a2"),
                           register struct BackFillMsg *m __asm("a1"))
{
    struct RastPort tmp;
    if (ncalls < 40)
    {
        calls[ncalls].l = m->Layer; calls[ncalls].b = m->Bounds;
        calls[ncalls].ox = m->OffsetX; calls[ncalls].oy = m->OffsetY;
        ncalls++;
    }
    tmp = *rp; tmp.Layer = NULL;
    SetAPen(&tmp, 3); SetDrMd(&tmp, JAM2);
    RectFill(&tmp, m->Bounds.MinX, m->Bounds.MinY, m->Bounds.MaxX, m->Bounds.MaxY);
    return 0;
}

static struct Hook hook = { { NULL }, (ULONG (*)())func, NULL, NULL };
static struct Screen *s;

/* the hook calls since the last time, in the order of their place on the
 * screen: the order of the rectangles is the layers library's own */
static void show(const char *what, struct Window *w)
{
    int i, j;
    ULONG area = 0;
    struct RastPort rp;
    WaitTOF(); WaitTOF();
    probe_s(what); probe_s(ncalls ? ": hook called," : ": no call,");
    for (i = 0; i < ncalls; i++)
    {
        area += (ULONG)(calls[i].b.MaxX - calls[i].b.MinX + 1) * (calls[i].b.MaxY - calls[i].b.MinY + 1);
    }
    probe_s(" area "); probe_dec(area);
    ncalls = 0;
    InitRastPort(&rp); rp.BitMap = s->RastPort.BitMap;
    for (j = 12; j < 120; j += 12)
    {
        probe_s("\n  ");
        for (i = 4; i < 320; i += 8) probe_dec(ReadPixel(&rp, i, j));
    }
    probe_ch('\n');
}

static struct Window *win(LONG l, LONG t, LONG wd, LONG h, ULONG flags, struct Hook *hk)
{
    struct TagItem ti[9];
    ti[0].ti_Tag = WA_Left;         ti[0].ti_Data = l;
    ti[1].ti_Tag = WA_Top;          ti[1].ti_Data = t;
    ti[2].ti_Tag = WA_Width;        ti[2].ti_Data = wd;
    ti[3].ti_Tag = WA_Height;       ti[3].ti_Data = h;
    ti[4].ti_Tag = WA_Flags;        ti[4].ti_Data = flags;
    ti[5].ti_Tag = WA_CustomScreen; ti[5].ti_Data = (ULONG)s;
    ti[6].ti_Tag = WA_BackFill;     ti[6].ti_Data = (ULONG)hk;
    ti[7].ti_Tag = WA_MaxWidth;     ti[7].ti_Data = 320;
    ti[8].ti_Tag = TAG_DONE;
    return OpenWindowTagList(NULL, ti);
}

static void one(const char *what, ULONG flags, BOOL border)
{
    struct Window *w, *c;
    ULONG f = flags | (border ? WFLG_DRAGBAR | WFLG_SIZEGADGET | WFLG_CLOSEGADGET : 0);

    P_SECTION(what);
    if (!(w = win(16, 20, 200, 60, f, &hook))) { probe_s("no window\n"); return; }
    P_LONG("layer has the hook", w->WLayer->BackFill == &hook);
    P_LONG("border layer has it", w->BorderRPort && w->BorderRPort->Layer && w->BorderRPort->Layer->BackFill == &hook);
    show("opened", w);
    SetAPen(w->RPort, 1);
    RectFill(w->RPort, 40, 20, 99, 39);
    EraseRect(w->RPort, 60, 20, 79, 39);
    show("drawn and erased", w);
    SetAPen(w->RPort, 2); SetBPen(w->RPort, 0);
    ScrollRaster(w->RPort, 8, 4, 24, 16, 120, 48);
    show("scrolled", w);
    c = win(60, 30, 80, 40, WFLG_BORDERLESS | WFLG_SMART_REFRESH, LAYERS_BACKFILL);
    show("covered", w);
    if (c) CloseWindow(c);
    show("uncovered", w);
    if (border)
    {
        SizeWindow(w, 40, 20); Delay(10);
        show("bigger", w);
        BeginRefresh(w); EndRefresh(w, TRUE);
        show("refreshed", w);
        MoveWindow(w, 8, 4); Delay(10);
        show("moved", w);
    }
    CloseWindow(w);
    show("closed", NULL);
}

int main(void)
{
    static UWORD pens[] = { ~0 };
    static struct TagItem st[] = { { SA_Depth, 2 }, { SA_Width, 640 }, { SA_Height, 200 }, { SA_DisplayID, HIRES_KEY }, { SA_Pens, (ULONG)pens }, { SA_Quiet, 1 }, { TAG_DONE } };
    struct Window *w;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    LayersBase = OpenLibrary((STRPTR)"layers.library", 39);
    if (!IntuitionBase || !GfxBase || !LayersBase || !(s = OpenScreenTagList(NULL, st))) return 0;
    one("borderless, smart refresh", WFLG_BORDERLESS | WFLG_SMART_REFRESH, FALSE);
    one("backdrop, borderless, simple refresh", WFLG_BACKDROP | WFLG_BORDERLESS | WFLG_SIMPLE_REFRESH, FALSE);
    one("smart refresh", WFLG_SMART_REFRESH, TRUE);
    one("simple refresh", WFLG_SIMPLE_REFRESH, TRUE);
    one("gimmezerozero", WFLG_GIMMEZEROZERO | WFLG_SMART_REFRESH, TRUE);
    P_SECTION("no hook (LAYERS_NOBACKFILL)");
    SetAPen(&s->RastPort, 2); RectFill(&s->RastPort, 0, 0, 319, 120);
    w = win(16, 20, 200, 60, WFLG_BORDERLESS | WFLG_SMART_REFRESH, LAYERS_NOBACKFILL);
    show("opened", w);
    if (w) CloseWindow(w);
    show("closed", NULL);
    CloseScreen(s);
    CloseLibrary(LayersBase); CloseLibrary((struct Library *)GfxBase); CloseLibrary(IntuitionBase);
    return 0;
}
