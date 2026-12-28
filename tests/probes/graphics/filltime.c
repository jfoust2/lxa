/*
 * Probe: the time that pens, dots and fills take, on a two-plane bitmap
 * without a layer: "as on 3.1" when it is between half and twice what the
 * cycle-exact A4000 (Copperline) needs, whose microseconds are in the table.
 * lxa's 68k code for them was up to forty times slower.  With any argument the
 * probe prints the microseconds.
 */
#include <exec/memory.h>
#include <devices/timer.h>
#include <graphics/gfxmacros.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <clib/timer_protos.h>
#include "probe.h"

struct GfxBase *GfxBase;
struct Device *TimerBase;

int main(int argc, char **argv)
{
    static const struct { const char *name; WORD n, us; } t[] = {
        { "SetAPen", 500, 7 }, { "WritePixel", 500, 14 }, { "ReadPixel", 500, 11 },
        { "RectFill 10x10", 200, 67 }, { "RectFill 160x100", 20, 2050 }, { "pattern 160x100", 20, 2100 },
        { "BltPattern 160x50", 40, 1070 }, { "triangle", 20, 950 }, { "ellipse", 10, 5900 },
    };
    static struct timerequest req;
    static struct RastPort rp;
    static struct BitMap bm;
    static struct AreaInfo ai;
    static struct TmpRas tr;
    static WORD areabuf[50];
    struct EClockVal a, b;
    UBYTE *ras, *mask;
    UWORD *pat;
    WORD i, k;

    OpenDevice((STRPTR)"timer.device", UNIT_ECLOCK, (struct IORequest *)&req, 0);
    TimerBase = req.tr_node.io_Device;
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);
    InitBitMap(&bm, 2, 320, 200);
    for (i = 0; i < 2; i++)
        bm.Planes[i] = AllocRaster(320, 200);
    ras = (UBYTE *)AllocRaster(320, 200);
    mask = AllocMem(2000, MEMF_CHIP | MEMF_CLEAR);
    for (i = 0; i < 2000; i++)
        mask[i] = 0x3c;
    pat = AllocMem(4, MEMF_CHIP);
    pat[0] = 0x5555; pat[1] = 0xaaaa;
    InitRastPort(&rp);
    rp.BitMap = &bm;
    SetRast(&rp, 0);
    InitArea(&ai, areabuf, 10);
    InitTmpRas(&tr, (PLANEPTR)ras, RASSIZE(320, 200));
    rp.AreaInfo = &ai;
    rp.TmpRas = &tr;
    SetAPen(&rp, 1);

    P_SECTION("time of a call");
    for (k = 0; k < (WORD)(sizeof(t) / sizeof(t[0])); k++) {
        ULONG f, us;

        if (k == 5)
            SetAfPt(&rp, pat, 1);
        WaitBlit();
        ReadEClock(&a);
        for (i = 0; i < t[k].n; i++) {
            WORD x = i & 127;
            switch (k) {
            case 0: SetAPen(&rp, 1); break;
            case 1: WritePixel(&rp, x, 60); break;
            case 2: ReadPixel(&rp, x, 60); break;
            case 3: RectFill(&rp, x, 60, x + 9, 69); break;
            case 4: case 5: RectFill(&rp, x, 30, x + 159, 129); break;
            case 6: BltPattern(&rp, (PLANEPTR)mask, x, 60, x + 159, 109, 20); break;
            case 7: AreaMove(&rp, 40, 40); AreaDraw(&rp, 80, 40); AreaDraw(&rp, 60, 80); AreaEnd(&rp); break;
            case 8: AreaEllipse(&rp, 80, 70, 60, 20); AreaEnd(&rp); break;
            }
        }
        WaitBlit();
        f = ReadEClock(&b);
        SetAfPt(&rp, NULL, 0);
        us = (b.ev_lo - a.ev_lo) * 1000 / (f / 1000) / t[k].n;
        P_STR(t[k].name, us * 2 < t[k].us ? "faster" : us > 2 * t[k].us ? "slower" : "as on 3.1");
        if (argc > 1)
        { probe_s("  us "); probe_dec((LONG)us); probe_ch(10); }
    }
    FreeMem(pat, 4);
    FreeMem(mask, 2000);
    FreeRaster((PLANEPTR)ras, 320, 200);
    for (i = 0; i < 2; i++)
        FreeRaster(bm.Planes[i], 320, 200);
    CloseLibrary((struct Library *)GfxBase);
    CloseDevice((struct IORequest *)&req);
    return 0;
}
