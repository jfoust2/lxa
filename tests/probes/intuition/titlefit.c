/*
 * Probe: how many characters of a window title fit, for windows of 100 to
 * 115 pixels with several sets of gadgets on lores and hires screens: the
 * first and last column of the title for each width (Fish 417 Alert's
 * title loses its last character on 3.1).
 */
#include <exec/memory.h>
#include <graphics/modeid.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "idump.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct Window *openwin(struct Screen *s, const char *title, WORD width, ULONG flags)
{
    return OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Left, 10, WA_Top, 20, WA_Width, width,
                          WA_Height, 40, WA_Title, (ULONG)title, WA_Flags, flags, TAG_END);
}

static void measure(struct Screen *s, const char *what, ULONG flags)
{
    WORD width;

    probe_s(what); probe_ch(':');
    for (width = 100; width < 116; width++) {
        struct Window *a = openwin(s, "", width, flags);
        struct Window *b = openwin(s, "MMMMMMMMMMMMMMMMMMMMMMMM", width, flags);
        LONG x, y, x0 = 999, x1 = -1;

        if (a && b)
            for (y = 1; y < 9; y += 2)
                for (x = 0; x < width; x++)
                    if (ReadPixel(a->RPort, x, y) != ReadPixel(b->RPort, x, y)) {
                        if (x < x0) x0 = x;
                        if (x > x1) x1 = x;
                    }
        probe_ch(' '); probe_dec(x0); probe_ch('-'); probe_dec(x1);
        if (b) CloseWindow(b);
        if (a) CloseWindow(a);
    }
    probe_ch('\n');
}

int main(void)
{
    static UWORD pens[] = { (UWORD)~0 };
    int i;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    for (i = 0; i < 2; i++) {
        struct Screen *s = OpenScreenTags(NULL, SA_Width, 320, SA_Height, 200, SA_Depth, 2, SA_DisplayID,
                                          i ? HIRES_KEY : LORES_KEY, SA_Pens, (ULONG)pens, SA_Quiet, TRUE, TAG_END);

        P_SECTION(i ? "hires" : "lores");
        measure(s, "none", 0);
        measure(s, "drag bar", WFLG_DRAGBAR);
        measure(s, "depth", WFLG_DEPTHGADGET);
        measure(s, "close", WFLG_CLOSEGADGET);
        measure(s, "close, depth", WFLG_CLOSEGADGET | WFLG_DEPTHGADGET);
        measure(s, "size", WFLG_SIZEGADGET);
        measure(s, "all", WFLG_CLOSEGADGET | WFLG_DEPTHGADGET | WFLG_SIZEGADGET | WFLG_DRAGBAR);
        measure(s, "borderless", WFLG_BORDERLESS);
        CloseScreen(s);
    }
    probe_flush();
    return 0;
}
