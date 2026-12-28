/*
 * Probe: random fills and dots - RectFill(), BltPattern() with and without a
 * mask, polygons, ellipses, WritePixel() and Flood() with every draw mode,
 * area pattern and write mask - into a bitmap without a layer and into
 * SMART_REFRESH and SIMPLE_REFRESH windows that another window covers in
 * part.  Checksums of the planes after every group; at the end the covering
 * window goes away and the backing store shows (it lies on words: at other
 * edges 3.1's masks differ by a dot or two).  lxa does these on the host
 * (src/lxa/lxa_gfxhost.c).
 * rdd: time 60
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/gfxmacros.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct GfxBase *GfxBase;
struct IntuitionBase *IntuitionBase;

#define W 200
#define H 100

static ULONG seed;
static WORD rnd(WORD n)
{
    seed = seed * 1103515245UL + 12345UL;
    return (WORD)((seed >> 16) % (UWORD)n);
}

static ULONG sum(struct BitMap *bm, WORD x0, WORD y0, WORD w, WORD h)
{
    ULONG s = 0;
    WORD p, y, x;
    for (p = 0; p < bm->Depth; p++)
        for (y = y0; y < y0 + h; y++) {
            UBYTE *r = bm->Planes[p] + (LONG)y * bm->BytesPerRow + (x0 >> 3);
            for (x = 0; x < w >> 3; x++)
                s = ((s << 5) | (s >> 27)) ^ (r[x] + p);
        }
    return s;
}

static const char *const ops[] = { "rect", "pattern", "mask", "mask+pattern", "area", "area+pattern",
                                   "ellipse", "dots", "flood" };
static UWORD *pat;
static UBYTE *mask, *ras;
static WORD areabuf[100];
static struct AreaInfo ai;
static struct TmpRas tr;

static void group(struct RastPort *rp, WORD op, WORD clip)
{
    static const UBYTE modes[] = { JAM1, JAM2, COMPLEMENT, JAM1 | INVERSVID, JAM2 | INVERSVID, COMPLEMENT | JAM2 };
    WORD i, k, n = op == 7 ? 300 : op == 8 ? 6 : 24;

    for (i = 0; i < n; i++) {
        WORD lo = clip ? -20 : 0, x0 = lo + rnd(W - lo), y0 = lo + rnd(H - lo), x1, y1, sz = 0;

        x1 = x0 + rnd(clip ? W : W - x0);
        y1 = y0 + rnd(clip ? H : H - y0);
        SetAPen(rp, rnd(4));
        SetBPen(rp, rnd(4));
        SetDrMd(rp, modes[rnd(6)]);
        rp->Mask = rnd(4) ? 0xff : 1 + rnd(3);
        if (op == 1 || op == 3 || op == 5) {
            sz = rnd(5);
            if (op >= 3 && sz == 2)     /* JAM1 with four rows has rules of its own */
                sz = 3;
            SetAfPt(rp, pat, sz);
        }
        switch (op) {
        case 0: case 1:
            RectFill(rp, x0, y0, x1, y1);
            break;
        case 2: case 3:
            /* a mask one word narrower than the words it covers in the
             * bitmap is not cut off at x1 on 3.1: as wide as it is here */
            x1 = x0 + ((x1 - x0) | 15);
            if (!clip && x1 >= 208)
                break;
            BltPattern(rp, (PLANEPTR)mask, x0, y0, x1, y1, 2 * (((x1 - x0) >> 4) + 1));
            break;
        case 4: case 5:
            AreaMove(rp, 10 + rnd(W - 20), 10 + rnd(H - 20));
            for (k = 2 + rnd(5); k > 0; k--)
                AreaDraw(rp, 10 + rnd(W - 20), 10 + rnd(H - 20));
            AreaEnd(rp);
            break;
        case 6:
            AreaEllipse(rp, 70 + rnd(60), 40 + rnd(20), 1 + rnd(60), 1 + rnd(30));
            AreaEnd(rp);
            break;
        case 7:
            if (clip || (x0 >= 0 && y0 >= 0))
                WritePixel(rp, x0, y0);
            break;
        case 8:
            SetDrMd(rp, JAM1);
            rp->Mask = 0xff;
            Flood(rp, 1, rnd(W), rnd(H));
            break;
        }
        SetAfPt(rp, NULL, 0);
#ifdef STEP     /* one line per call, to find a difference */
        WaitBlit();
        probe_s(ops[op]); probe_ch(' '); probe_dec(i); probe_s(": "); probe_hex(sum(rp->BitMap, 0, 0, rp->BitMap->BytesPerRow * 8, rp->BitMap->Rows), 8);
        probe_s(" xy "); probe_dec(x0); probe_ch(','); probe_dec(y0); probe_ch(','); probe_dec(x1); probe_ch(','); probe_dec(y1);
        probe_s(" dm "); probe_dec(rp->DrawMode); probe_s(" mask "); probe_dec(rp->Mask); probe_s(" pens "); probe_dec(rp->FgPen);
        probe_dec(rp->BgPen); probe_s(" sz "); probe_dec(sz); probe_ch('\n');
        SetRast(rp, 0);
#endif
    }
    rp->Mask = 0xff;
}

static void run(const char *name, struct RastPort *rp, struct BitMap *bm, WORD x, WORD y, WORD w, WORD h, WORD clip)
{
    WORD op;

    P_SECTION(name);
    InitArea(&ai, areabuf, 20);
    InitTmpRas(&tr, (PLANEPTR)ras, RASSIZE(320, 200));
    rp->AreaInfo = &ai;
    rp->TmpRas = &tr;
    SetAPen(rp, 0);
    SetDrMd(rp, JAM1);
    for (op = 0; op < 9; op++) {
        seed = 4711 + op;
        SetRast(rp, op == 8 ? 0 : 2);
        if (op == 8)
            group(rp, 6, clip);
        group(rp, op, clip);
        WaitBlit();
        P_HEX(ops[op], sum(bm, x, y, w, h));
    }
}

int main(void)
{
    static struct RastPort rp;
    static struct BitMap bm;
    struct Screen *s;
    struct Window *w, *c;
    WORD i, k;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);
    pat = AllocMem(64, MEMF_CHIP | MEMF_CLEAR);
    mask = AllocMem(8000, MEMF_CHIP);
    ras = AllocMem(RASSIZE(320, 200), MEMF_CHIP | MEMF_CLEAR);
    seed = 99;
    for (i = 0; i < 32; i++) pat[i] = rnd(32767) ^ (rnd(2) << 15);
    for (i = 0; i < 8000; i++) mask[i] = rnd(256);

    InitBitMap(&bm, 2, 208, H);
    for (i = 0; i < 2; i++) {
        bm.Planes[i] = AllocRaster(208, H);
        BltClear(bm.Planes[i], RASSIZE(208, H), 1);
    }
    InitRastPort(&rp);
    rp.BitMap = &bm;
    run("bitmap", &rp, &bm, 0, 0, 208, H, 0);

    s = OpenScreenTags(NULL, SA_Width, 320, SA_Height, 200, SA_Depth, 2, SA_Quiet, TRUE, SA_ShowTitle, FALSE,
                       SA_DetailPen, 1, SA_BlockPen, 0, TAG_DONE);
    for (k = 0; k < 2; k++) {
        SetRast(&s->RastPort, 0);
        w = OpenWindowTags(NULL, WA_CustomScreen, s, WA_Left, 21, WA_Top, 15, WA_Width, W, WA_Height, H,
                           WA_Borderless, TRUE, k ? WA_SimpleRefresh : WA_SmartRefresh, TRUE,
                           WA_BackFill, LAYERS_BACKFILL, WA_NoCareRefresh, TRUE, TAG_DONE);
        c = OpenWindowTags(NULL, WA_CustomScreen, s, WA_Left, 96, WA_Top, 50, WA_Width, 80, WA_Height, 90,
                           WA_Borderless, TRUE, WA_NoCareRefresh, TRUE, TAG_DONE);
        Delay(10);
        run(k ? "simple refresh window" : "smart refresh window", w->RPort, s->RastPort.BitMap, 0, 0, 320, 200, 1);
        CloseWindow(c);
        Delay(5);
        if (!k)
            P_HEX("uncovered", sum(s->RastPort.BitMap, 0, 0, 320, 200));
        CloseWindow(w);
    }
    CloseScreen(s);
    for (i = 0; i < 2; i++)
        FreeRaster(bm.Planes[i], 208, H);
    FreeMem(ras, RASSIZE(320, 200));
    FreeMem(mask, 8000);
    FreeMem(pat, 64);
    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
