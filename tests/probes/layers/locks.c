/*
 * Probe: LockLayer(), LockLayers(), LockLayerInfo(), LockLayerRom() and
 * their counters in the structures, SortLayerCR(), CreateBehindHookLayer().
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/clip.h>
#include <graphics/layers.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <clib/layers_protos.h>
#include <inline/exec.h>
#include <inline/graphics.h>
#include <inline/layers.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;
extern struct GfxBase *GfxBase;
struct Library *LayersBase = NULL;

static struct Layer_Info *li;
static struct Layer *a, *b, *c;

static void n(LONG v) { probe_ch(' '); probe_dec(v); }

static void st(const char *t)
{
    probe_s(t);
    probe_s(": info");
    n(li->Lock.ss_NestCount);
    n(li->Lock.ss_QueueCount);
    n(li->LockLayersCount);
    probe_s(" layers");
    n(a->Lock.ss_NestCount);
    n(b->Lock.ss_NestCount);
    n(c->Lock.ss_NestCount);
    probe_ch('\n');
}

static void crs(const char *t, struct Layer *l)
{
    struct ClipRect *cr;
    int k = 0;

    probe_s(t);
    probe_ch(':');
    for (cr = l->ClipRect; cr && k < 20; cr = cr->Next, k++) {
        n(cr->bounds.MinX); probe_ch(','); probe_dec(cr->bounds.MinY);
        probe_ch('-'); probe_dec(cr->bounds.MaxX); probe_ch(','); probe_dec(cr->bounds.MaxY);
    }
    probe_ch('\n');
}

int main(void)
{
    static const BYTE d[8][2] = { { 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 }, { 1, 1 }, { -1, 1 }, { 1, -1 }, { -1, -1 } };
    static const char *const dn[8] = { "sort 0 1", "sort 0 -1", "sort 1 0", "sort -1 0", "sort 1 1", "sort -1 1", "sort 1 -1", "sort -1 -1" };
    struct BitMap *bm;
    int i;

    if (!(LayersBase = OpenLibrary((STRPTR)"layers.library", 37)))
        return 20;
    bm = AllocBitMap(200, 100, 1, BMF_CLEAR, NULL);
    li = NewLayerInfo();
    a = CreateUpfrontLayer(li, bm, 10, 10, 150, 90, LAYERSIMPLE, NULL);
    b = CreateUpfrontLayer(li, bm, 40, 30, 60, 50, LAYERSMART, NULL);
    c = CreateBehindHookLayer(li, bm, 0, 0, 199, 99, LAYERSIMPLE, LAYERS_NOBACKFILL, NULL);
    probe_s("behind: ");
    probe_dec(li->top_layer == b && b->back == a && a->back == c && !c->back);
    probe_dec(c->BackFill == LAYERS_NOBACKFILL);
    probe_ch('\n');
    st("start");
    LockLayer(0, a); st("LockLayer");
    LockLayer(0, a); st("LockLayer again");
    LockLayerRom(a); st("LockLayerRom");
    UnlockLayerRom(a); UnlockLayer(a); UnlockLayer(a); st("unlocked");
    LockLayerInfo(li); st("LockLayerInfo");
    LockLayerInfo(li); st("LockLayerInfo again");
    UnlockLayerInfo(li); UnlockLayerInfo(li); st("unlocked");
    LockLayers(li); st("LockLayers");
    LockLayers(li); st("LockLayers again");
    UnlockLayers(li); st("UnlockLayers");
    UnlockLayers(li); st("UnlockLayers");
    LockLayer(0, a);
    /* (the order layers.library makes them in is its own; from here on
     * it is known) */
    SortLayerCR(a, 1, 1);
    crs("rects", a);
    for (i = 0; i < 8; i++) {
        SortLayerCR(a, d[i][0], d[i][1]);
        crs(dn[i], a);
    }
    SortLayerCR(a, 0, 0);
    crs("sort 0 0", a);
    UnlockLayer(a);
    DeleteLayer(0, b);
    DeleteLayer(0, a);
    DeleteLayer(0, c);
    DisposeLayerInfo(li);
    FreeBitMap(bm);
    CloseLibrary(LayersBase);
    return 0;
}
