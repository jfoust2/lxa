/*
 * Probe: OpenScreenTags(SA_Colors, ...).  The screen GadToolsBox generates
 * (Fish 731, Oberon AllInOneTest) sets its eight colours with a ColorSpec
 * array.  Prints the colour map after opening screens with SA_Colors alone,
 * with values wider than four bits, with an index beyond the screen's
 * depth, and with SA_Colors32 in front of and behind it.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static void show(const char *label, struct Screen *s)
{
    WORD i;

    P_SECTION(label);
    if (!s) {
        probe_s("no screen\n");
        return;
    }
    for (i = 0; i < 8; i++) {
        ULONG t[3];

        GetRGB32(s->ViewPort.ColorMap, i, 1, t);
        probe_s("pen "); probe_dec(i);
        probe_s(": rgb4 "); probe_hex(GetRGB4(s->ViewPort.ColorMap, i), 4);
        probe_s(" rgb32 "); probe_hex(t[0], 8); probe_ch(' '); probe_hex(t[1], 8);
        probe_ch(' '); probe_hex(t[2], 8); probe_ch('\n');
    }
    CloseScreen(s);
}

int main(void)
{
    static struct ColorSpec plain[] = {
        { 0, 0x5, 0x5, 0x5 }, { 1, 0x0, 0x0, 0x0 }, { 2, 0xB, 0xB, 0xB }, { 3, 0x8, 0x8, 0x8 },
        { 4, 0xF, 0x0, 0x0 }, { 5, 0x0, 0x0, 0xF }, { 6, 0x0, 0xF, 0x0 }, { 7, 0xD, 0xD, 0xA },
        { -1, 0, 0, 0 } };
    static struct ColorSpec wide[] = {
        { 1, 0x1F, 0xF0, 0xFFF }, { 2, 0xABCD, 0x8000, 0x0012 }, { 6, 0x3, 0x4, 0x5 },
        { 1, 0x7, 0x7, 0x7 },                 /* an index twice */
        { 9, 0xF, 0xF, 0xF },                 /* beyond the 8 colours */
        { -1, 0, 0, 0 } };
    static struct ColorSpec two[] = { { 1, 0xA, 0xB, 0xC }, { 2, 0x1, 0x2, 0x3 }, { -1, 0, 0, 0 } };
    static ULONG c32[] = { (2UL << 16) | 1, 0x11111111, 0x22222222, 0x33333333,
                           0xDDDDDDDD, 0xEEEEEEEE, 0xFFFFFFFF, 0 };

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 39);
    if (!IntuitionBase || !GfxBase)
        return 20;
    show("no SA_Colors", OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200, SA_Depth, 3,
                                         SA_Title, (ULONG)"sacolors", TAG_END));
    show("SA_Colors, eight colours", OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200,
         SA_Depth, 3, SA_Colors, (ULONG)plain, SA_Title, (ULONG)"sacolors", TAG_END));
    show("SA_Colors, wide values", OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200,
         SA_Depth, 3, SA_Colors, (ULONG)wide, SA_Title, (ULONG)"sacolors", TAG_END));
    show("SA_Colors, then SA_Colors32", OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200,
         SA_Depth, 3, SA_Colors, (ULONG)two, SA_Colors32, (ULONG)c32,
         SA_Title, (ULONG)"sacolors", TAG_END));
    show("SA_Colors32, then SA_Colors", OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200,
         SA_Depth, 3, SA_Colors32, (ULONG)c32, SA_Colors, (ULONG)two,
         SA_Title, (ULONG)"sacolors", TAG_END));
    show("SA_Colors NULL", OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200,
         SA_Depth, 3, SA_Colors, 0, SA_Title, (ULONG)"sacolors", TAG_END));
    probe_flush();
    return 0;
}
