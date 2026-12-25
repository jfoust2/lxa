/*
 * Probe: every pixel Text() touches with bold and italic styles, in JAM1
 * and JAM2 over pen 3 (Fish 597 FloatIcon: bold italic console text sets
 * the column left of its first cell).
 */
#include <exec/types.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/text.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <inline/exec.h>
#include <inline/graphics.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct GfxBase *GfxBase = NULL;

int main(void)
{
    static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, FPF_ROMFONT };
    static const UBYTE st[] = { 0, FSF_BOLD, FSF_ITALIC, FSF_BOLD | FSF_ITALIC, FSF_BOLD | FSF_UNDERLINED };
    static const char *sn[] = { "plain", "bold", "italic", "bold italic", "bold underlined" };
    static const char *tx[] = { "Mu", "!A", "T.", "\xa9 " };
    struct RastPort rp;
    struct BitMap *bm;
    struct TextFont *f;
    WORD s, t, m, x, y;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    f = GfxBase ? OpenFont(&ta) : NULL;
    bm = f ? AllocBitMap(64, 12, 2, BMF_CLEAR, NULL) : NULL;
    if (!bm)
        return 20;
    InitRastPort(&rp);
    rp.BitMap = bm;
    SetFont(&rp, f);
    for (s = 0; s < 5; s++)
        for (m = 0; m < 2; m++)
            for (t = 0; t < 4; t++) {
                SetDrMd(&rp, JAM1);
                SetAPen(&rp, 3);
                RectFill(&rp, 0, 0, 63, 11);
                SetAPen(&rp, 1); SetBPen(&rp, 0); SetDrMd(&rp, m ? JAM2 : JAM1);
                SetSoftStyle(&rp, st[s], 0xff);
                Move(&rp, 20, 8);
                Text(&rp, (STRPTR)tx[t], 2);
                probe_s(sn[s]); probe_s(m ? " JAM2 " : " JAM1 "); probe_s(tx[t]);
                probe_s(" cp_x "); probe_dec(rp.cp_x); probe_ch('\n');
                for (y = 1; y < 11; y++) {
                    probe_s("  ");
                    for (x = 14; x < 44; x++)
                        probe_ch('0' + (char)ReadPixel(&rp, x, y));
                    probe_ch('\n');
                }
            }
    FreeBitMap(bm);
    probe_flush();
    return 0;
}
