/*
 * Probe: SetRGB4()/SetRGB4CM() with gun values wider than four bits.
 * Test Maker (Fish 958) calls SetRGB4(vp, 0, 1, 1, 0x80000001) - only the
 * low byte of each gun register is loaded - and its background is
 * (17,17,25) on 3.1.  Prints GetRGB4() and GetRGB32() for several such
 * values in each gun.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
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

static ULONG vals[] = { 0x00000001, 0x80000001, 0x80000007, 0x10000000, 0x08000002, 0x00000013,
                        0x000000f0, 0x00000100, 0x00010005, 0x12345678, 0xffffffff, 0x0f000000 };

static void show(struct ColorMap *cm, ULONG v)
{
    ULONG t[3];

    GetRGB32(cm, 1, 1, t);
    probe_hex(v, 8); probe_s(": rgb4 "); probe_hex(GetRGB4(cm, 1), 4);
    probe_s(" rgb32 "); probe_hex(t[0], 8); probe_ch(' '); probe_hex(t[1], 8);
    probe_ch(' '); probe_hex(t[2], 8); probe_ch('\n');
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL,
                                   (UBYTE *)"setrgb4wide", NULL, NULL };
    struct Screen *s;
    struct ColorMap *cm;
    WORD i;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    if (!IntuitionBase || !GfxBase)
        return 20;
    s = OpenScreen(&ns);
    if (!s)
        return 20;
    cm = s->ViewPort.ColorMap;
    P_SECTION("SetRGB4, red");
    for (i = 0; i < 12; i++) { SetRGB4(&s->ViewPort, 1, vals[i], 0, 0); show(cm, vals[i]); }
    P_SECTION("SetRGB4, green");
    for (i = 0; i < 12; i++) { SetRGB4(&s->ViewPort, 1, 0, vals[i], 0); show(cm, vals[i]); }
    P_SECTION("SetRGB4, blue");
    for (i = 0; i < 12; i++) { SetRGB4(&s->ViewPort, 1, 0, 0, vals[i]); show(cm, vals[i]); }
    P_SECTION("SetRGB4CM, red");
    for (i = 0; i < 12; i++) { SetRGB4CM(cm, 1, vals[i], 0, 0); show(cm, vals[i]); }
    P_SECTION("SetRGB4CM, green");
    for (i = 0; i < 12; i++) { SetRGB4CM(cm, 1, 0, vals[i], 0); show(cm, vals[i]); }
    P_SECTION("SetRGB4CM, blue");
    for (i = 0; i < 12; i++) { SetRGB4CM(cm, 1, 0, 0, vals[i]); show(cm, vals[i]); }
    CloseScreen(s);
    probe_flush();
    return 0;
}
