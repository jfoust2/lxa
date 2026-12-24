/*
 * Probe: drawing far down an interleaved hires-interlaced screen.
 * In an interleaved 640x400 bitmap of 8 planes a row is 640 bytes, so a
 * pixel's byte offset passes 65535 at row 103.  ADPro's FRED opens such a
 * screen (SA_Interleaved); lxa computed some offsets in 16 bits and drew
 * the lower rows over the upper ones.  Each drawing call is checked with
 * ReadPixel() at the place drawn and at the place a 16-bit offset would hit.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/modeid.h>
#include <graphics/gfxmacros.h>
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

static struct RastPort *rp;

static void at(const char *what, WORD x, WORD y)
{
    probe_s(what);
    probe_s(" (");
    probe_dec(x);
    probe_ch(',');
    probe_dec(y);
    probe_s(") = ");
    probe_dec((LONG)ReadPixel(rp, x, y));
    probe_ch('\n');
}

static void run(UWORD depth, ULONG interleaved)
{
    struct Screen *s;
    WORD y;
    LONG n;

    probe_s("depth ");
    probe_dec(depth);
    probe_s(interleaved ? " interleaved\n" : " plain\n");
    s = OpenScreenTags(NULL, SA_Width, 640, SA_Height, 400, SA_Depth, depth,
                       SA_DisplayID, HIRESLACE_KEY, SA_Quiet, TRUE,
                       SA_Interleaved, interleaved, TAG_DONE);
    if (!s) {
        probe_s(" no screen\n");
        return;
    }
    rp = &s->RastPort;
    SetRast(rp, 0);

    SetAPen(rp, 5);
    WritePixel(rp, 100, 350);
    at(" WritePixel", 100, 350);

    SetAPen(rp, 6);
    RectFill(rp, 300, 300, 340, 310);
    at(" RectFill", 320, 305);
    at(" RectFill", 300, 300);
    at(" RectFill", 340, 310);
    at(" beside", 341, 311);

    SetAPen(rp, 3);
    Move(rp, 200, 0);
    Draw(rp, 200, 399);
    at(" vertical", 200, 0);
    at(" vertical", 200, 150);
    at(" vertical", 200, 399);
    Move(rp, 0, 390);
    Draw(rp, 639, 390);
    at(" horizontal", 0, 390);
    at(" horizontal", 639, 390);

    SetAPen(rp, 7);
    SetDrMd(rp, JAM1);
    Move(rp, 400, 380);
    Text(rp, (STRPTR)"I", 1);
    n = 0;
    for (y = 374; y <= 381; y++)
        if (ReadPixel(rp, 403, y) == 7 || ReadPixel(rp, 404, y) == 7)
            n++;
    probe_s(" Text rows with pen 7 at y 374..381: ");
    probe_dec(n);
    probe_ch('\n');

    /* nothing may have landed in the rows above */
    n = 0;
    for (y = 1; y < 290; y++) {
        WORD x;
        for (x = 0; x < 640; x += 4)
            if (x != 200 && ReadPixel(rp, x, y) != 0)
                n++;
    }
    probe_s(" stray pixels in rows 1..289: ");
    probe_dec(n);
    probe_ch('\n');
    CloseScreen(s);
}

int main(void)
{
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    if (!IntuitionBase || !GfxBase) {
        probe_s("no libraries\n");
        probe_flush();
        return 20;
    }
    run(8, TRUE);
    run(4, TRUE);
    run(8, FALSE);
    probe_flush();
    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
