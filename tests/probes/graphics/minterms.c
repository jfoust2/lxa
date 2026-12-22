/*
 * Probe: RastPort.minterms[] and RectFill().
 *
 * graphics.library keeps one blitter minterm per plane in rp->minterms,
 * computed from FgPen, BgPen and DrawMode, and a solid RectFill() uses it.
 * Old programs (DPaint II/III) write minterms themselves after SetAPen()
 * (0x6a = "invert this plane", 0xaa = "leave it") to XOR-highlight a
 * gadget.  Prints the minterms 3.1 computes for each pen/mode, then fills
 * a rectangle over a known pattern with hand-written minterms and prints
 * the resulting pens.  (3.1's Draw(), WritePixel() and pattern RectFill()
 * use written minterms too; lxa does not yet: roadmap Phase 255.)
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <inline/exec.h>
#include <inline/graphics.h>
#include <string.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct GfxBase *GfxBase = NULL;

static void show(struct RastPort *rp, const char *what)
{
    P_BYTES(what, rp->minterms, 8);
}

/* pens 0..7 in columns 0..7, rows 0..3 */
static void pattern(struct RastPort *rp)
{
    WORD x;
    SetDrMd(rp, JAM2);
    for (x = 0; x < 8; x++)
    {
        SetAPen(rp, x);
        RectFill(rp, x * 4, 0, x * 4 + 3, 3);
    }
}

static void readback(struct RastPort *rp, const char *what)
{
    UBYTE pens[8];
    WORD x;
    for (x = 0; x < 8; x++)
        pens[x] = (UBYTE)ReadPixel(rp, x * 4 + 1, 1);
    P_BYTES(what, pens, 8);
}

static void custom(struct RastPort *rp, UBYTE dm, UBYTE pen, UBYTE m0, UBYTE m1, UBYTE m2,
                   const char *what)
{
    pattern(rp);
    SetDrMd(rp, dm);
    SetAPen(rp, pen);
    rp->minterms[0] = m0;
    rp->minterms[1] = m1;
    rp->minterms[2] = m2;
    RectFill(rp, 0, 0, 31, 3);
    readback(rp, what);
}

int main(void)
{
    struct BitMap *bm;
    struct RastPort rp;
    static const UBYTE modes[] = { JAM1, JAM2, COMPLEMENT, JAM1 | INVERSVID, JAM2 | INVERSVID };
    static const char *mname[] = { "JAM1", "JAM2", "COMPLEMENT", "JAM1|INV", "JAM2|INV" };
    char buf[40];
    static const char dig[] = "01234567";
    WORD m, fg, bg;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);
    if (!GfxBase)
        return 20;
    bm = AllocBitMap(32, 4, 3, BMF_CLEAR, NULL);
    if (!bm)
        return 20;
    InitRastPort(&rp);
    rp.BitMap = bm;
    show(&rp, "InitRastPort");

    P_SECTION("minterms per pen and mode");
    for (m = 0; m < 5; m++)
        for (fg = 0; fg < 8; fg += 5)
            for (bg = 0; bg < 8; bg += 3)
            {
                SetDrMd(&rp, modes[m]);
                SetAPen(&rp, fg);
                SetBPen(&rp, bg);
                strcpy(buf, mname[m]);
                strcat(buf, " fg=x bg=x");
                buf[strlen(buf) - 6] = dig[fg];
                buf[strlen(buf) - 1] = dig[bg];
                show(&rp, buf);
            }
    SetDrMd(&rp, JAM2); SetBPen(&rp, 0); SetAPen(&rp, 3);
    show(&rp, "JAM2 SetAPen(3) last");
    SetAPen(&rp, 1); SetBPen(&rp, 6); SetDrMd(&rp, JAM1);
    show(&rp, "JAM1 SetDrMd last a1 b6");
    SetABPenDrMd(&rp, 2, 5, JAM2);
    show(&rp, "SetABPenDrMd(2,5,JAM2)");
    SetWriteMask(&rp, 0x05);
    show(&rp, "after SetWriteMask(5)");
    SetWriteMask(&rp, 0xff);

    P_SECTION("RectFill with written minterms");
    pattern(&rp);
    readback(&rp, "pattern");
    custom(&rp, JAM2, 1, 0x6a, 0xaa, 0xaa, "JAM2 a1 6a aa aa");
    custom(&rp, JAM2, 1, 0xaa, 0x6a, 0x6a, "JAM2 a1 aa 6a 6a");
    custom(&rp, JAM2, 1, 0x0a, 0xfa, 0xaa, "JAM2 a1 0a fa aa");
    custom(&rp, JAM1, 1, 0x6a, 0xaa, 0xaa, "JAM1 a1 6a aa aa");
    custom(&rp, COMPLEMENT, 1, 0xaa, 0xaa, 0xaa, "COMP a1 aa aa aa");
    custom(&rp, JAM2, 1, 0x3a, 0xca, 0x5a, "JAM2 a1 3a ca 5a");
    custom(&rp, JAM2, 1, 0x00, 0xff, 0x80, "JAM2 a1 00 ff 80");
    custom(&rp, JAM2, 1, 0x40, 0x20, 0x10, "JAM2 a1 40 20 10");

    show(&rp, "after the fills");

    FreeBitMap(bm);
    CloseLibrary((struct Library *)GfxBase);
    return 0;
}
