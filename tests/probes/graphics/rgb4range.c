/*
 * Probe: SetRGB4() and SetRGB4CM() with full 32-bit gun values.  Express
 * Paint 2.0 passes its palette's nibbles sign-extended (-6 for 10).  The
 * registers are loaded in assembler: GCC's inline stubs load only the low
 * byte or word of such arguments and leave garbage above it.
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

void rgb4(APTR base, APTR obj, const ULONG *guns, LONG cmap);
asm("	.text\n"
    "	.even\n"
    "	.globl _rgb4\n"
    "_rgb4:\n"
    "	movem.l	d2-d3/a2/a6,-(sp)\n"
    "	move.l	20(sp),a6\n"
    "	move.l	24(sp),a0\n"
    "	move.l	28(sp),a2\n"
    "	moveq	#2,d0\n"
    "	movem.l	(a2),d1-d3\n"
    "	tst.l	32(sp)\n"
    "	bne.s	1f\n"
    "	jsr	-288(a6)\n"
    "	bra.s	2f\n"
    "1:	jsr	-630(a6)\n"
    "2:	movem.l	(sp)+,d2-d3/a2/a6\n"
    "	rts\n");

static const ULONG v[] = {5, 0x10, 0x35, 0xfa, 0x100, 0x705, 0x1000, 0x2005, 0xfffa, 0x10000, 0x30005,
                          0x100000, 0x1000000, 0x6000005, 0x10000000, 0x80000003, 0x12345678,
                          0xfffffffa, 0xffffffff};

int main(void)
{
    struct NewScreen ns = {0, 0, 320, 200, 4, 0, 1, 0, CUSTOMSCREEN, NULL, NULL, NULL, NULL};
    struct Screen *scr;
    struct ColorMap *cm, *sm;
    ULONG t[3], u[3], zero[3] = {0, 0, 0}, gun[3];
    int i, g;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    if (!GfxBase || !IntuitionBase || !(cm = GetColorMap(16)) || !(scr = OpenScreen(&ns)))
        return 20;
    sm = scr->ViewPort.ColorMap;
    for (g = 0; g < 3; g++)
        for (i = 0; i < (int)(sizeof(v) / sizeof(v[0])); i++) {
            gun[0] = gun[1] = gun[2] = 0;
            gun[g] = v[i];
            rgb4(GfxBase, cm, zero, 1);
            rgb4(GfxBase, cm, gun, 1);
            GetRGB32(cm, 2, 1, u);
            rgb4(GfxBase, &scr->ViewPort, zero, 0);
            rgb4(GfxBase, &scr->ViewPort, gun, 0);
            GetRGB32(sm, 2, 1, t);
            probe_s(g == 0 ? "red   " : g == 1 ? "green " : "blue  ");
            probe_hex(v[i], 8);
            probe_s(": SetRGB4CM "); probe_hex(GetRGB4(cm, 2), 4); probe_ch(' ');
            probe_hex(u[0] >> 24, 2); probe_ch(' '); probe_hex(u[1] >> 24, 2); probe_ch(' '); probe_hex(u[2] >> 24, 2);
            probe_s(", SetRGB4 "); probe_hex(t[0] >> 24, 2); probe_ch(' ');
            probe_hex(t[1] >> 24, 2); probe_ch(' '); probe_hex(t[2] >> 24, 2); probe_ch('\n');
        }
    CloseScreen(scr);
    FreeColorMap(cm);
    return 0;
}
