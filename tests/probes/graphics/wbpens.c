/*
 * Probe (Phase 253): the Workbench screen's colours in its pen table - what
 * ObtainBestPenA() and FindColor() give a picture shown there, and how many
 * pens can still be had.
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

int main(void)
{
    static const ULONG c[][3] = { { 170, 170, 170 }, { 0, 0, 0 }, { 255, 255, 255 }, { 102, 136, 187 }, { 255, 0, 0 }, { 0, 200, 0 }, { 255, 255, 0 }, { 200, 0, 200 }, { 100, 130, 180 }, { 160, 160, 160 } };
    static const char *pn[] = { "exact", "image", "icon", "gui" };
    static const LONG prec[] = { PRECISION_EXACT, PRECISION_IMAGE, PRECISION_ICON, PRECISION_GUI };
    struct Screen *s;
    struct ColorMap *cm;
    int i, k;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    s = LockPubScreen(NULL);
    cm = s->ViewPort.ColorMap;
    P_LONG("pen table", cm->PalExtra != NULL);
    for (k = 0; k < 5; k++)
    {
        struct TagItem t[] = { { k < 4 ? OBP_Precision : TAG_IGNORE, k < 4 ? prec[k] : 0 }, { OBP_FailIfBad, FALSE }, { TAG_DONE } };
        probe_s(k < 4 ? pn[k] : "no precision"); probe_ch(':');
        for (i = 0; i < 10; i++)
        {
            LONG p = ObtainBestPenA(cm, c[i][0] * 0x01010101, c[i][1] * 0x01010101, c[i][2] * 0x01010101, t);
            probe_ch(' '); probe_dec(p);
            if (p >= 0) ReleasePen(cm, p);
        }
        probe_ch('\n');
    }
    probe_s("FindColor:");
    for (i = 0; i < 10; i++) { probe_ch(' '); probe_dec(FindColor(cm, c[i][0] * 0x01010101, c[i][1] * 0x01010101, c[i][2] * 0x01010101, -1)); }
    probe_ch('\n');
    probe_s("exclusive pens:");
    for (i = 0; i < 8; i++) { LONG p = ObtainPen(cm, i, 0, 0, 0, PENF_EXCLUSIVE | PENF_NO_SETCOLOR); probe_ch(' '); probe_dec(p); if (p >= 0) ReleasePen(cm, p); }
    probe_s("\nany exclusive: "); { LONG p = ObtainPen(cm, -1, 0, 0, 0, PENF_EXCLUSIVE | PENF_NO_SETCOLOR); probe_dec(p); if (p >= 0) ReleasePen(cm, p); }
    probe_s("\nshared pens:");
    for (i = 0; i < 8; i++) { ULONG rgb[3]; LONG p; GetRGB32(cm, i, 1, rgb); p = ObtainPen(cm, i, rgb[0], rgb[1], rgb[2], 0); probe_ch(' '); probe_dec(p); if (p >= 0) ReleasePen(cm, p); }
    probe_ch('\n');
    UnlockPubScreen(NULL, s);
    P_SECTION("FindColor: equal colours and equal distances");
    {
        static const UBYTE m[8] = { 100, 200, 100, 0, 200, 0, 50, 50 };
        static const UBYTE f[] = { 100, 200, 0, 50, 150, 75, 25, 255 };
        struct ColorMap *own = GetColorMap(8);
        for (i = 0; i < 8; i++) { ULONG v = m[i] * 0x01010101UL; SetRGB32CM(own, i, v, v, v); }
        for (k = 7; k >= -1; k -= 2)
        {
            probe_s("  up to "); probe_dec(k); probe_ch(':');
            for (i = 0; i < 8; i++) { ULONG v = f[i] * 0x01010101UL; probe_ch(' '); probe_dec(FindColor(own, v, v, v, k)); }
            probe_ch('\n');
        }
        /* between two pens: the lowest 32 bit value that gets the brighter
         * one, for grey, one gun alone, and with the pens swapped */
        {
            static const UBYTE pr[][2] = { { 100, 200 }, { 50, 100 }, { 0, 255 }, { 0, 1 }, { 16, 17 }, { 0x11, 0x22 }, { 33, 66 }, { 7, 200 } };
            for (i = 0; i < 8; i++)
            {
                probe_s("  between "); probe_dec(pr[i][0]); probe_s(" and "); probe_dec(pr[i][1]); probe_ch(':');
                for (k = 0; k < 4; k++)
                {
                    ULONG a = pr[i][k & 1] * 0x01010101UL, b = pr[i][!(k & 1)] * 0x01010101UL, lo = 0, hi = 0xffffffff;
                    LONG bright = (k & 1) ? 0 : 1;
                    SetRGB32CM(own, 0, a, k & 2 ? 0 : a, k & 2 ? 0 : a);
                    SetRGB32CM(own, 1, b, k & 2 ? 0 : b, k & 2 ? 0 : b);
                    while (lo < hi)
                    {
                        ULONG v = lo + (hi - lo) / 2;
                        if (FindColor(own, v, k & 2 ? 0 : v, k & 2 ? 0 : v, 1) == bright) hi = v; else lo = v + 1;
                    }
                    probe_ch(' '); probe_hex(lo, 8);
                }
                probe_ch('\n');
            }
        }
        /* black against a grey, asked with one or two guns: the lowest value
         * that gets the grey */
        {
            static const UBYTE gr[] = { 170, 160, 100, 51, 20 };
            for (i = 0; i < 5; i++)
                for (k = 0; k < 2; k++)
                {
                    ULONG a = gr[i] * 0x01010101UL;
                    int m2;
                    probe_s("  black and grey "); probe_dec(gr[i]); probe_s(k ? " first:" : " last:");
                    SetRGB32CM(own, k, 0, 0, 0); SetRGB32CM(own, !k, a, a, a);
                    for (m2 = 1; m2 < 7; m2++)
                    {
                        ULONG lo = 0, hi = 0xffffffff;
                        while (lo < hi)
                        {
                            ULONG v = lo + (hi - lo) / 2;
                            if (FindColor(own, m2 & 1 ? v : 0, m2 & 2 ? v : 0, m2 & 4 ? v : 0, 1) == !k) hi = v; else lo = v + 1;
                        }
                        probe_ch(' '); probe_hex(lo, 8);
                    }
                    probe_ch('\n');
                }
        }
        FreeColorMap(own);
    }
    CloseLibrary((struct Library *)GfxBase); CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
