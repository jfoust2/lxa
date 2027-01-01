/*
 * Probe (Phase 254): which shared pen ObtainBestPenA() takes for a colour,
 * on a screen with no free pens and on one with some left.
 * rdd: time 60
 */
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/gfxbase.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <inline/exec.h>
#include <inline/intuition.h>
#include <inline/graphics.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;

static ULONG seed = 12345;
static ULONG rnd(void) { seed = seed * 1103515245UL + 12345; return (seed >> 16) & 0xff; }

int main(void)
{
    static const LONG prec[] = { PRECISION_IMAGE, PRECISION_GUI };
    int free, round, k, i;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    for (round = 0; round < 6; round++)
    {
        struct TagItem st[] = { { SA_Depth, 3 }, { SA_SharePens, TRUE }, { SA_Quiet, TRUE }, { TAG_DONE } };
        struct Screen *s = OpenScreenTagList(NULL, st);
        struct ColorMap *cm = s->ViewPort.ColorMap;

        free = round & 1 ? 3 : 0;
        for (i = 0; i < 8 - free; i++)
        {
            ULONG r = rnd(), g = rnd(), b = rnd();
            LONG p = ObtainPen(cm, i, r * 0x01010101, g * 0x01010101, b * 0x01010101, 0);
            probe_s(" "); probe_dec(p); probe_ch('='); probe_hex(r << 16 | g << 8 | b, 6);
        }
        probe_s("\n  colours");
        for (i = 0; i < 8; i++) { ULONG c[3]; GetRGB32(cm, i, 1, c); probe_ch(' '); probe_hex((c[0] >> 24) << 16 | (c[1] >> 24) << 8 | c[2] >> 24, 6); }
        probe_ch('\n');
        for (k = 0; k < 2; k++)
        {
            struct TagItem t[] = { { OBP_Precision, prec[k] }, { OBP_FailIfBad, FALSE }, { TAG_DONE } };
            probe_s(k ? "gui   " : "image ");
            for (i = 0; i < 150; i++)
            {
                ULONG r = rnd() * 0x01010101, g = rnd() * 0x01010101, b = rnd() * 0x01010101;
                LONG p = ObtainBestPenA(cm, r, g, b, t);
                probe_dec(p);
                if (p >= 0) ReleasePen(cm, p);
            }
            probe_ch('\n');
        }
        CloseScreen(s);
    }
    return 0;
}
