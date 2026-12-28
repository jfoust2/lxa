/*
 * Probe: Flood() with a TmpRas and without one: Fish 474 Imperium Romanum
 * never sets rp->TmpRas and its boxes are filled on 3.1.  (3.1 then works
 * in memory that is not its own, so that case comes last; one that is too
 * small crashes it sooner or later and is not measured.)
 */
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/gfxmacros.h>
#include <graphics/rastport.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *GfxBase;

int main(void)
{
    static const LONG sizes[] = { 512, 128, -1 };
    static struct RastPort rp;
    static struct TmpRas tr;
    struct BitMap *bm;
    UBYTE *ras;
    WORD c, mode, x, y;

    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    bm = AllocBitMap(64, 16, 2, BMF_CLEAR, NULL);
    ras = AllocMem(1024, MEMF_CHIP | MEMF_CLEAR);
    for (mode = 1; mode >= 0; mode--) for (c = 0; c < 2 + (mode == 0); c++) {
        LONG r;
        InitRastPort(&rp); rp.BitMap = bm; SetRast(&rp, 0);
        SetAPen(&rp, 1); Move(&rp, 2, 1); Draw(&rp, 20, 1); Draw(&rp, 20, 8); Draw(&rp, 10, 11); Draw(&rp, 2, 8); Draw(&rp, 2, 1);
        for (x = 0; x < 1024; x++) ras[x] = 0;
        if (sizes[c] >= 0) { InitTmpRas(&tr, (PLANEPTR)ras, sizes[c]); rp.TmpRas = &tr; }
        SetAPen(&rp, 2); SetOPen(&rp, 1);
        r = Flood(&rp, mode, 5, 5);
        WaitBlit();
        probe_s("-- mode "); probe_dec(mode); probe_s(" TmpRas "); probe_dec(sizes[c]); probe_s(": returns "); probe_dec(r != 0);
        probe_s(" TmpRas "); probe_dec(rp.TmpRas != NULL); probe_s(" fg "); probe_dec(rp.FgPen); probe_ch('\n');
        for (y = 0; y < 13; y++) { probe_s("  "); for (x = 0; x < 24; x++) probe_ch('0' + ReadPixel(&rp, x, y)); probe_ch('\n'); }
        for (y = 0, x = 512; x < 1024; x++) if (ras[x]) y = 1;
        if (y) probe_s("  wrote behind the TmpRas\n");
    }
    FreeMem(ras, 1024); FreeBitMap(bm);
    CloseLibrary(GfxBase);
    return 0;
}
