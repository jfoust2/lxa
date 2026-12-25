/*
 * Probe: line positions of an EasyRequest() body with empty lines (Fish 970
 * AddressMaster) and the size of the requester.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static void one(const char *label, const char *body)
{
    struct EasyStruct es = { sizeof(struct EasyStruct), 0, (UBYTE *)"T", (UBYTE *)body, (UBYTE *)"OK" };
    struct Window *w = BuildEasyRequestArgs(NULL, &es, 0, NULL);
    WORD x, y;

    probe_s(label); probe_s(": ");
    if (!w || w == (struct Window *)1) { probe_s("none\n"); return; }
    probe_dec(w->Width); probe_ch('x'); probe_dec(w->Height); probe_s(" ink rows");
    {
        BOOL in = FALSE;
        for (y = 14; y < w->Height - 20; y++) {
            BOOL ink = FALSE;
            for (x = 12; x < w->Width - 12 && !ink; x++)
                ink = ReadPixel(w->RPort, x, y) == 1;
            if (ink && !in) { probe_ch(' '); probe_dec(y); }
            if (!ink && in) { probe_s(".."); probe_dec(y - 1); }
            in = ink;
        }
    }
    probe_ch('\n');
    FreeSysRequest(w);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    one("one line", "HHH");
    one("two lines", "HHH\nHHH");
    one("three lines", "HHH\nHHH\nHHH");
    one("empty line between", "HHH\n\nHHH");
    one("two empty lines between", "HHH\n\n\nHHH");
    one("empty between, then more", "HHH\n\nHHH\nHHH\nHHH");
    one("space line between", "HHH\n \nHHH");
    one("empty first line", "\nHHH");
    one("empty last line", "HHH\n");
    one("two empty last lines", "HHH\n\n");
    one("empty body", "");
    probe_flush();
    return 0;
}
