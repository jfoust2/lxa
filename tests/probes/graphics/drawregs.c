/*
 * Probe: the drawing calls that leave the RastPort in a1.  Scratch registers
 * are not preserved by contract, but assembler programs of the 1.x years
 * found out what Kickstart keeps: FontEditor 1.19 (1986) loads a1 once and
 * then makes a series of Move() and Draw() calls.  Only calls that keep a1
 * on 3.1 are listed; Text(), ReadPixel(), SetRast(), ScrollRaster(), a
 * clipped Draw() and Intuition's drawing calls do not.  Coordinates are
 * WORDs: the upper halves of the registers hold rubbish here, as they do in
 * that program.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <graphics/rastport.h>
#include <graphics/gfxmacros.h>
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

#define KEEP 0x5a5a5a5aUL
#define W(v) (0x2a2a0000UL | (UWORD)(v))

static ULONG in[9];             /* d0-d5 a0 a1 + base */
ULONG out[4];

static void call(APTR base, LONG lvo)
{
    register APTR r_a2 __asm("a2") = (APTR)((UBYTE *)base + lvo);
    register APTR r_a3 __asm("a3") = in;
    in[8] = (ULONG)base;
    __asm__ __volatile__ ("movem.l d2-d7/a4-a6,-(sp)\n\t"
                          "movem.l (a3),d0-d5/a0-a1\n\t"
                          "move.l 32(a3),a6\n\t"
                          "jsr (a2)\n\t"
                          "movem.l d0-d1/a0-a1,_out\n\t"
                          "movem.l (sp)+,d2-d7/a4-a6"
                          : "+r" (r_a2), "+r" (r_a3)
                          : : "d0", "d1", "a0", "a1", "cc", "memory");
}

static void set(ULONG d0, ULONG d1, ULONG d2, ULONG d3, ULONG d4, ULONG d5, APTR a0, APTR a1)
{
    in[0] = d0; in[1] = d1; in[2] = d2; in[3] = d3; in[4] = d4; in[5] = d5;
    in[6] = (ULONG)a0; in[7] = (ULONG)a1;
}

static void show(const char *what)
{
    probe_s(what);
    probe_s(out[3] == in[7] ? ": a1 kept\n" : ": a1 lost\n");
}

#define G(name, lvo) do { call(GfxBase, lvo); show(name); } while (0)
#define N ((APTR)KEEP)

static WORD poly[6] = { 5, 5, 30, 9, 12, 25 };

static void lines(struct RastPort *rp, const char *what)
{
    probe_s("-- "); probe_s(what); probe_ch('\n');
    set(W(10), W(12), KEEP, KEEP, KEEP, KEEP, N, rp);  G("Move", -240);
    set(W(40), W(12), KEEP, KEEP, KEEP, KEEP, N, rp);  G("Draw right", -246);
    set(W(40), W(30), KEEP, KEEP, KEEP, KEEP, N, rp);  G("Draw down", -246);
    set(W(10), W(30), KEEP, KEEP, KEEP, KEEP, N, rp);  G("Draw left", -246);
    set(W(10), W(30), KEEP, KEEP, KEEP, KEEP, N, rp);  G("Draw point", -246);
    set(W(25), W(13), KEEP, KEEP, KEEP, KEEP, N, rp);  G("Draw slanted", -246);
}

static void all(struct RastPort *rp, const char *what)
{
    P_SECTION(what);
    set(W(1), KEEP, KEEP, KEEP, KEEP, KEEP, N, rp);    G("SetAPen", -342);
    set(W(0), KEEP, KEEP, KEEP, KEEP, KEEP, N, rp);    G("SetBPen", -348);
    set(W(1), KEEP, KEEP, KEEP, KEEP, KEEP, N, rp);    G("SetDrMd", -354);
    lines(rp, "solid");
    SetDrPt(rp, 0xf0f0);
    lines(rp, "patterned");
    SetDrPt(rp, 0xffff);
    SetDrMd(rp, COMPLEMENT);
    lines(rp, "complement");
    SetDrMd(rp, JAM2);
    set(W(4), W(5), W(20), W(21), KEEP, KEEP, N, rp);  G("RectFill", -306);
    set(W(6), W(7), KEEP, KEEP, KEEP, KEEP, N, rp);    G("WritePixel", -324);
    set(W(-6), W(7), KEEP, KEEP, KEEP, KEEP, N, rp);   G("WritePixel outside", -324);
    set(W(-6), W(7), KEEP, KEEP, KEEP, KEEP, N, rp);   G("ReadPixel outside", -318);
    set(W(3), KEEP, KEEP, KEEP, KEEP, KEEP, poly, rp); G("PolyDraw", -336);
    set(W(20), W(20), W(8), W(6), KEEP, KEEP, N, rp);  G("DrawEllipse", -180);
    Move(rp, 5, 15);
    set(KEEP, KEEP, KEEP, KEEP, KEEP, KEEP, N, rp);    G("ClearEOL", -42);
    set(KEEP, KEEP, KEEP, KEEP, KEEP, KEEP, N, rp);    G("AskSoftStyle", -84);
    set(0, 0xff, KEEP, KEEP, KEEP, KEEP, N, rp);       G("SetSoftStyle", -90);
}

int main(void)
{
    static struct NewWindow nw = { 20, 20, 200, 80, 0, 1, 0, WFLG_ACTIVATE | WFLG_NOCAREREFRESH,
                                   NULL, NULL, (UBYTE *)"drawregs", NULL, NULL, 0, 0, 0, 0, WBENCHSCREEN };
    struct Window *w;
    struct RastPort rp;
    struct BitMap bm;

    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 0);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 0);
    if (!GfxBase || !IntuitionBase)
        return 20;
    InitBitMap(&bm, 2, 64, 40);
    bm.Planes[0] = AllocMem(8 * 40 * 2, MEMF_CHIP | MEMF_CLEAR);
    w = OpenWindow(&nw);
    if (!bm.Planes[0] || !w)
        return 20;
    bm.Planes[1] = bm.Planes[0] + 8 * 40;
    InitRastPort(&rp);
    rp.BitMap = &bm;

    all(w->RPort, "window");

    P_SECTION("bitmap without layer");
    set(W(1), KEEP, KEEP, KEEP, KEEP, KEEP, N, &rp);   G("SetAPen", -342);
    set(W(10), W(12), KEEP, KEEP, KEEP, KEEP, N, &rp); G("Move", -240);
    set(W(40), W(12), KEEP, KEEP, KEEP, KEEP, N, &rp); G("Draw right", -246);
    set(W(40), W(30), KEEP, KEEP, KEEP, KEEP, N, &rp); G("Draw down", -246);
    set(W(10), W(13), KEEP, KEEP, KEEP, KEEP, N, &rp); G("Draw slanted", -246);
    set(W(4), W(5), W(20), W(21), KEEP, KEEP, N, &rp); G("RectFill", -306);
    set(W(6), W(7), KEEP, KEEP, KEEP, KEEP, N, &rp);   G("WritePixel", -324);

    CloseWindow(w);
    FreeMem(bm.Planes[0], 8 * 40 * 2);
    CloseLibrary((struct Library *)IntuitionBase);
    CloseLibrary((struct Library *)GfxBase);
    return 0;
}
