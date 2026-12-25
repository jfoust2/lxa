/*
 * Probe: which drawing calls render through hand-written rp->minterms:
 * WritePixel(), Draw(), PolyDraw(), RectFill() with a pattern, BltPattern(),
 * Text(), and what SetAPen() and SetDrMd() put back. See graphics/minterms
 * for the solid RectFill().
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/gfxmacros.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <inline/exec.h>
#include <inline/graphics.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct GfxBase *GfxBase = NULL;
static struct RastPort rp;

/* pens 0..7 in columns of 4 pixels, 8 rows */
static void prepare(UBYTE dm, UBYTE fg, UBYTE bg, UBYTE m0, UBYTE m1, UBYTE m2)
{
    WORD x;

    SetDrMd(&rp, JAM2);
    for (x = 0; x < 8; x++) {
        SetAPen(&rp, x);
        RectFill(&rp, x * 4, 0, x * 4 + 3, 7);
    }
    SetDrMd(&rp, dm);
    SetAPen(&rp, fg);
    SetBPen(&rp, bg);
    rp.minterms[0] = m0; rp.minterms[1] = m1; rp.minterms[2] = m2;
}

static void show(const char *what)
{
    WORD x, y;
    char prev[33], cur[33];

    probe_s(what); probe_ch('\n');
    prev[0] = 0;
    for (y = 0; y < 8; y++) {
        BOOL same = TRUE;
        for (x = 0; x < 32; x++) {
            cur[x] = '0' + (char)ReadPixel(&rp, x, y);
            if (cur[x] != prev[x]) same = FALSE;
        }
        cur[32] = 0;
        if (y == 0 || !same) { probe_s("  "); probe_dec(y); probe_ch(' '); probe_s(cur); probe_ch('\n'); }
        for (x = 0; x < 33; x++) prev[x] = cur[x];
    }
}

static void all(const char *title, UBYTE dm, UBYTE fg, UBYTE bg, UBYTE m0, UBYTE m1, UBYTE m2)
{
    static const UWORD pat[2] = { 0xF0F0, 0x3333 };
    static const WORD poly[] = { 31, 3, 0, 3 };
    static const UBYTE bits[4] = { 0xAA, 0x0F, 0xFF, 0x33 };
    static UBYTE *mask;
    WORD x;

    if (!mask && (mask = AllocMem(4, MEMF_CHIP)))
        for (x = 0; x < 4; x++)
            mask[x] = bits[x];
    P_SECTION(title);
    prepare(dm, fg, bg, m0, m1, m2);
    for (x = 0; x < 32; x += 2)
        WritePixel(&rp, x, 3);
    show("WritePixel");
    prepare(dm, fg, bg, m0, m1, m2);
    Move(&rp, 0, 3); Draw(&rp, 31, 3);
    show("Draw");
    prepare(dm, fg, bg, m0, m1, m2);
    SetDrPt(&rp, 0xF0F0);
    rp.minterms[0] = m0; rp.minterms[1] = m1; rp.minterms[2] = m2;
    Move(&rp, 0, 3); Draw(&rp, 31, 3);
    show("Draw, dashed");
    SetDrPt(&rp, 0xFFFF);
    prepare(dm, fg, bg, m0, m1, m2);
    Move(&rp, 0, 0); Draw(&rp, 31, 7);
    show("Draw, sloped");
    prepare(dm, fg, bg, m0, m1, m2);
    Move(&rp, 0, 3); PolyDraw(&rp, 2, (WORD *)poly);
    show("PolyDraw");
    prepare(dm, fg, bg, m0, m1, m2);
    SetAfPt(&rp, (UWORD *)pat, 1);
    RectFill(&rp, 0, 2, 31, 5);
    show("RectFill, pattern");
    SetAfPt(&rp, NULL, 0);
    prepare(dm, fg, bg, m0, m1, m2);
    BltPattern(&rp, mask, 0, 3, 31, 3, 4);
    show("BltPattern, mask");
    prepare(dm, fg, bg, m0, m1, m2);
    Move(&rp, 0, 6); Text(&rp, (STRPTR)"HiHi", 4);
    show("Text");
}

int main(void)
{
    struct BitMap *bm;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    bm = GfxBase ? AllocBitMap(32, 8, 3, BMF_CLEAR, NULL) : NULL;
    if (!bm)
        return 20;
    InitRastPort(&rp);
    rp.BitMap = bm;
    all("6a aa aa, JAM2 pen 1 on 0", JAM2, 1, 0, 0x6a, 0xaa, 0xaa);
    all("6a aa aa, JAM1 pen 1 on 0", JAM1, 1, 0, 0x6a, 0xaa, 0xaa);
    all("6a ca 0a, JAM1 pen 7 on 2", JAM1, 7, 2, 0x6a, 0xca, 0x0a);
    all("ca 6a aa, COMPLEMENT", COMPLEMENT, 1, 0, 0xca, 0x6a, 0xaa);
    FreeBitMap(bm);
    probe_flush();
    return 0;
}
