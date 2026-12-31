/*
 * Probe: what SetRGB4() and LoadRGB4() leave in D1.  Programs
 * with 16-bit ints (Fish 549 Reversi) load only the low word of a gun, so
 * the upper word left by the previous call becomes part of the next colour.
 */
#include <exec/types.h>
#include <graphics/gfxbase.h>
#include <graphics/view.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include <inline/exec.h>
#include <inline/graphics.h>
#include <inline/intuition.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct GfxBase *GfxBase = NULL;
struct IntuitionBase *IntuitionBase = NULL;

/* regs: D0-D3, A0, A1 in; D0, D1 out */
void call6(APTR base, LONG lvo, ULONG *regs);
asm("	.text\n"
    "	.even\n"
    "	.globl _call6\n"
    "_call6:\n"
    "	movem.l	d2-d3/a2/a6,-(sp)\n"
    "	move.l	20(sp),a6\n"
    "	move.l	28(sp),a2\n"
    "	move.l	24(sp),d0\n"
    "	pea	1f(pc)\n"
    "	pea	0(a6,d0.l)\n"
    "	movem.l	(a2),d0-d3/a0-a1\n"
    "	rts\n"
    "1:	movem.l	d0-d1,(a2)\n"
    "	movem.l	(sp)+,d2-d3/a2/a6\n"
    "	rts\n");

static const ULONG g[][3] = {{0, 0, 0}, {5, 0, 0}, {0, 5, 0}, {0, 0, 5}, {15, 15, 15}, {0x20000, 0, 0},
                             {0x4c580000, 0, 0}, {0, 0x4c580000, 0}, {0, 0, 0x4c580000},
                             {0xfffffffa, 0xfffffffa, 0xfffffffa}, {0x12345678, 1, 2}};
static UWORD tab[16] = {0x123, 0x456, 0x789, 0xabc};

int main(void)
{
    struct NewScreen ns = {0, 0, 320, 200, 4, 0, 1, 0, CUSTOMSCREEN, NULL, NULL, NULL, NULL};
    struct Screen *scr;
    ULONG r[6];
    int i, n;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    if (!GfxBase || !IntuitionBase || !(scr = OpenScreen(&ns)))
        return 20;
    for (i = 0; i < (int)(sizeof(g) / sizeof(g[0])); i++)
        for (n = 1; n < 32; n += 14) {
                r[0] = n; r[1] = g[i][0]; r[2] = g[i][1]; r[3] = g[i][2]; r[5] = 0;
                r[4] = (ULONG)&scr->ViewPort;
                call6(GfxBase, -288, r);
                probe_s("SetRGB4 "); probe_dec(n); probe_ch(' ');
                probe_hex(g[i][0], 8); probe_ch(' '); probe_hex(g[i][1], 8); probe_ch(' '); probe_hex(g[i][2], 8);
                probe_s(": D1 "); probe_hex(r[1], 8); probe_ch('\n');
            }
    for (n = 1; n < 32; n += 14) {
        r[0] = n; r[1] = 0x4c581234; r[4] = (ULONG)&scr->ViewPort; r[5] = (ULONG)tab;
        call6(GfxBase, -192, r);
        probe_s("LoadRGB4 "); probe_dec(n); probe_s(": D1 "); probe_hex(r[1], 8); probe_ch('\n');
    }
    CloseScreen(scr);
    return 0;
}
