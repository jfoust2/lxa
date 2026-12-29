/*
 * Probe: what layers.library passes to backfill hooks and to
 * DoHookClipRects(), InstallClipRegion()/InstallLayerHook() results, and
 * the areas that region operations make.  3.1 cuts an area into other
 * rectangles than lxa does, which no program can rely on: the probe compares
 * the covered pixels (a count and a checksum).
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/clip.h>
#include <graphics/layers.h>
#include <graphics/regions.h>
#include <utility/hooks.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <clib/layers_protos.h>
#include <inline/exec.h>
#include <inline/graphics.h>
#include <inline/layers.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct GfxBase *GfxBase;
struct Library *LayersBase;

struct Msg { struct Layer *layer; struct Rectangle bounds; LONG ox, oy; };
static struct { struct Msg m; struct RastPort *rp; } seen[32];
static int nseen;
static struct Layer *la, *lb, *lc;

static ULONG func(register struct Hook *h __asm("a0"), register struct RastPort *rp __asm("a2"),
                  register struct Msg *m __asm("a1"))
{
    if (nseen < 32) {
        seen[nseen].m = *m;
        seen[nseen].rp = rp;
    }
    nseen++;
    return 0;
}

static struct Hook hook = { { NULL }, (ULONG (*)())func, NULL, NULL };

static void rect(const struct Rectangle *r)
{
    probe_ch('(');
    probe_dec(r->MinX);
    probe_ch(',');
    probe_dec(r->MinY);
    probe_s(")-(");
    probe_dec(r->MaxX);
    probe_ch(',');
    probe_dec(r->MaxY);
    probe_ch(')');
}

#define AW 256
#define AH 160
static UBYTE area[AW * AH];     /* how often a pixel is covered */

static void cover(int x0, int y0, int x1, int y1)
{
    int x, y;

    for (y = y0 < 0 ? 0 : y0; y <= y1 && y < AH; y++)
        for (x = x0 < 0 ? 0 : x0; x <= x1 && x < AW; x++)
            area[y * AW + x]++;
}

/* the covered pixels since the last call */
static void covered(void)
{
    int x, y, n = 0, twice = 0;
    struct Rectangle b = { 9999, 9999, -1, -1 };
    ULONG h = 0;

    for (y = 0; y < AH; y++)
        for (x = 0; x < AW; x++) {
            UBYTE *a = &area[y * AW + x];

            if (*a) {
                n++;
                twice += *a > 1;
                h = (h << 1 | h >> 31) + (ULONG)y * 1009 + x;
                if (x < b.MinX) b.MinX = x;
                if (x > b.MaxX) b.MaxX = x;
                if (y < b.MinY) b.MinY = y;
                if (y > b.MaxY) b.MaxY = y;
                *a = 0;
            }
        }
    probe_dec(n);
    probe_s(" pixels ");
    if (n) {
        rect(&b);
        probe_ch(' ');
        probe_hex(h, 8);
    }
    if (twice) {
        probe_s(", more than once ");
        probe_dec(twice);
    }
    probe_ch('\n');
}

/* the calls of the hook: their areas in the layer's own coordinates */
static void show(const char *t)
{
    int i, no = 0;

    probe_s(t);
    probe_s(": ");
    for (i = 0; i < nseen && i < 32; i++) {
        struct Layer *l = seen[i].m.layer;
        struct Rectangle *b = &seen[i].m.bounds;

        no += !l;
        cover(seen[i].m.ox, seen[i].m.oy, seen[i].m.ox + b->MaxX - b->MinX, seen[i].m.oy + b->MaxY - b->MinY);
    }
    if (no)
        probe_s("no layer, ");
    covered();
    nseen = 0;
}

static void region(const char *t, struct Region *r, LONG res)
{
    struct RegionRectangle *q;
    int n = 0;

    for (q = r->RegionRectangle; q && n < 200; q = q->Next, n++)
        cover(r->bounds.MinX + q->bounds.MinX, r->bounds.MinY + q->bounds.MinY,
              r->bounds.MinX + q->bounds.MaxX, r->bounds.MinY + q->bounds.MaxY);
    probe_s(t);
    probe_s(" -> ");
    probe_dec(res);
    probe_s(", ");
    covered();
}

static void setr(struct Rectangle *r, int a, int b, int c, int d)
{
    r->MinX = a;
    r->MinY = b;
    r->MaxX = c;
    r->MaxY = d;
}

static ULONG seed = 12345;
static int rnd(int n)
{
    seed = seed * 1103515245 + 12345;
    return (int)((seed >> 16) % n);
}

static void regions(void)
{
    struct Region *a = NewRegion(), *b = NewRegion();
    struct Rectangle r;
    int i;

    region("new", a, 0);
    setr(&r, 10, 10, 50, 50);
    region("clear in empty", a, ClearRectRegion(a, &r));
    AndRectRegion(a, &r);
    region("and with empty", a, 0);
    region("or", a, OrRectRegion(a, &r));
    region("or the same", a, OrRectRegion(a, &r));
    setr(&r, 30, 30, 70, 70);
    region("or overlapping", a, OrRectRegion(a, &r));
    setr(&r, 40, 0, 45, 80);
    region("or across", a, OrRectRegion(a, &r));
    setr(&r, 20, 20, 60, 40);
    region("clear", a, ClearRectRegion(a, &r));
    setr(&r, 0, 35, 100, 60);
    region("xor", a, XorRectRegion(a, &r));
    setr(&r, 15, 15, 65, 55);
    AndRectRegion(a, &r);
    region("and", a, 0);
    ClearRegion(a);
    region("ClearRegion", a, 0);
    setr(&r, 0, 0, 9, 9);
    OrRectRegion(a, &r);
    setr(&r, 10, 0, 19, 9);
    region("touching", a, OrRectRegion(a, &r));
    setr(&r, 0, 10, 19, 19);
    region("touching below", a, OrRectRegion(a, &r));
    setr(&r, 5, 5, 14, 14);
    OrRectRegion(b, &r);
    setr(&r, 16, 16, 30, 30);
    OrRectRegion(b, &r);
    region("the other", b, 0);
    region("AndRegionRegion", a, AndRegionRegion(b, a));
    region("XorRegionRegion", a, XorRegionRegion(b, a));
    setr(&r, 0, 0, 7, 40);
    OrRectRegion(a, &r);
    region("OrRegionRegion", a, OrRegionRegion(b, a));
    region("source after", b, 0);
    ClearRegion(a);
    ClearRegion(b);
    for (i = 0; i < 24; i++) {
        int x = rnd(60), y = rnd(60), k = rnd(6);
        LONG v = 0;
        struct Region *t = i & 1 ? b : a;

        setr(&r, x, y, x + rnd(40), y + rnd(40));
        probe_s("random ");
        probe_dec(k);
        probe_ch(' ');
        rect(&r);
        switch (k) {
        case 0: case 1: case 2: v = OrRectRegion(t, &r); break;
        case 3: v = ClearRectRegion(t, &r); break;
        case 4: v = XorRectRegion(t, &r); break;
        case 5: v = OrRegionRegion(i & 1 ? a : b, t); break;
        }
        region("", t, v);
    }
    region("and of both", a, AndRegionRegion(b, a));
    DisposeRegion(a);
    DisposeRegion(b);
}

int main(void)
{
    struct Layer_Info *li;
    struct BitMap *bm;
    struct Rectangle r;
    struct Region *cr, *old;
    struct Hook *oh;
    struct RastPort rp;

    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 39);
    LayersBase = OpenLibrary("layers.library", 39);
    regions();

    bm = AllocBitMap(320, 200, 2, BMF_CLEAR, NULL);
    li = NewLayerInfo();
    oh = InstallLayerInfoHook(li, &hook);
    probe_s("first LayerInfo hook ");
    probe_dec((LONG)oh);
    probe_ch('\n');
    la = CreateUpfrontHookLayer(li, bm, 20, 10, 119, 89, LAYERSMART, &hook, NULL);
    show("create a");
    lb = CreateUpfrontHookLayer(li, bm, 60, 40, 159, 119, LAYERSIMPLE, &hook, NULL);
    show("create b over a");
    lc = CreateBehindHookLayer(li, bm, 0, 0, 79, 59, LAYERSIMPLE, &hook, NULL);
    show("create c behind");

    setr(&r, 10, 10, 60, 60);
    DoHookClipRects(&hook, la->rp, &r);
    show("DoHookClipRects a");
    DoHookClipRects(&hook, lb->rp, &r);
    show("DoHookClipRects b");
    DoHookClipRects(&hook, lc->rp, &r);
    show("DoHookClipRects c");
    ScrollLayer(0, lb, 7, 9);
    show("ScrollLayer b 7,9");
    DoHookClipRects(&hook, lb->rp, &r);
    show("DoHookClipRects b scrolled");
    ScrollLayer(0, lb, -7, -9);
    nseen = 0;
    setr(&r, -20, -20, 500, 500);
    DoHookClipRects(&hook, lb->rp, &r);
    show("larger than the layer");
    setr(&r, 200, 200, 210, 210);
    DoHookClipRects(&hook, lb->rp, &r);
    show("outside");
    InitRastPort(&rp);
    rp.BitMap = bm;
    setr(&r, -5, 5, 400, 50);
    DoHookClipRects(&hook, &rp, &r);
    show("no layer");

    cr = NewRegion();
    setr(&r, 5, 5, 30, 30);
    OrRectRegion(cr, &r);
    setr(&r, 20, 20, 90, 70);
    OrRectRegion(cr, &r);
    old = InstallClipRegion(la, cr);
    probe_s("InstallClipRegion returned ");
    probe_s(old ? "a region\n" : "0\n");
    setr(&r, 0, 0, 99, 79);
    DoHookClipRects(&hook, la->rp, &r);
    show("a with a clip region");
    EraseRect(la->rp, 0, 0, 99, 79);
    show("EraseRect with a clip region");
    old = InstallClipRegion(la, NULL);
    probe_s("InstallClipRegion returned ");
    probe_s(old == cr ? "the region\n" : "something else\n");
    EraseRect(la->rp, 10, 10, 90, 60);
    show("EraseRect");
    oh = InstallLayerHook(la, LAYERS_NOBACKFILL);
    probe_s("InstallLayerHook returned ");
    probe_s(oh == &hook ? "the hook\n" : "something else\n");
    EraseRect(la->rp, 0, 0, 99, 79);
    show("EraseRect without backfill");
    InstallLayerHook(la, &hook);
    MoveLayer(0, lb, 10, 5);
    show("MoveLayer b");
    SizeLayer(0, la, 10, 10);
    show("SizeLayer a");
    SizeLayer(0, lb, 6, -8);
    show("SizeLayer b");
    BehindLayer(0, lb);
    show("BehindLayer b");
    UpfrontLayer(0, lc);
    show("UpfrontLayer c");
    DeleteLayer(0, lc);
    lc = NULL;
    show("delete c");
    DeleteLayer(0, lb);
    lb = NULL;
    show("delete b");
    DeleteLayer(0, la);
    la = NULL;
    show("delete a");
    DisposeRegion(cr);
    DisposeLayerInfo(li);
    FreeBitMap(bm);
    CloseLibrary(LayersBase);
    CloseLibrary((struct Library *)GfxBase);
    return 0;
}
