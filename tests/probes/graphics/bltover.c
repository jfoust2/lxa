/*
 * Probe: BltBitMap(), BltBitMapRastPort() and BltMaskBitMapRastPort() from
 * a rectangle that is larger than the source bitmap says: the blitter goes
 * on in memory, nothing is clipped.  Fish 543 AudioScope copies 592 columns
 * from a bitmap of 560.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *GfxBase;
static UBYTE *mem, *out, *mask;

static ULONG sum(void)
{
    ULONG h = 5381;
    int i;

    for (i = 0; i < 16 * 32; i++) {
        h = h * 33 + out[i];
        out[i] = 0;
    }
    return h;
}

int main(void)
{
    static struct { WORD bpr, rows, sx, sy, w, h; } t[] = {
        { 8, 16, 0, 0, 64, 16 }, { 8, 16, 0, 0, 80, 16 }, { 8, 16, 16, 0, 64, 16 }, { 8, 16, 5, 3, 100, 10 },
        { 8, 16, 0, 0, 64, 24 }, { 8, 16, 0, 10, 40, 20 }, { 8, 0, 0, 0, 40, 10 }, { 8, 16, 70, 2, 30, 8 },
        { 8, 16, 0, 20, 30, 8 }
    };
    struct BitMap s, d;
    struct RastPort rp;
    int i;

    GfxBase = OpenLibrary("graphics.library", 37);
    mem = AllocMem(1024, MEMF_CHIP | MEMF_CLEAR);
    out = AllocMem(16 * 32, MEMF_CHIP | MEMF_CLEAR);
    mask = AllocMem(1024, MEMF_CHIP);
    for (i = 0; i < 1024; i++) {
        mem[i] = i * 7 + (i >> 3);
        mask[i] = 0xff;
    }
    InitBitMap(&d, 1, 128, 32);
    d.Planes[0] = (PLANEPTR)out;
    InitRastPort(&rp);
    rp.BitMap = &d;
    for (i = 0; i < (int)(sizeof(t) / sizeof(t[0])); i++) {
        InitBitMap(&s, 1, t[i].bpr * 8, t[i].rows);
        s.Planes[0] = (PLANEPTR)mem;
        probe_dec(t[i].bpr); probe_ch('x'); probe_dec(t[i].rows); probe_ch(' ');
        probe_dec(t[i].sx); probe_ch(','); probe_dec(t[i].sy); probe_ch(' ');
        probe_dec(t[i].w); probe_ch('x'); probe_dec(t[i].h); probe_ch(':');
        BltBitMap(&s, t[i].sx, t[i].sy, &d, 3, 2, t[i].w, t[i].h, 0xc0, 0xff, NULL);
        WaitBlit();
        probe_ch(' '); probe_hex(sum(), 8);
        BltBitMapRastPort(&s, t[i].sx, t[i].sy, &rp, 3, 2, t[i].w, t[i].h, 0xc0);
        WaitBlit();
        probe_ch(' '); probe_hex(sum(), 8);
        BltMaskBitMapRastPort(&s, t[i].sx, t[i].sy, &rp, 3, 2, t[i].w, t[i].h, 0xe0, (PLANEPTR)mask);
        WaitBlit();
        probe_ch(' '); probe_hex(sum(), 8);
        probe_ch('\n');
    }
    probe_flush();
    return 0;
}
