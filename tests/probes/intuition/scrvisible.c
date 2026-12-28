/*
 * Probe: ScreenPosition(SPOS_MAKEVISIBLE) - where a screen goes so that a
 * box on it can be seen - for screens of the display's size that were
 * pulled down and for screens larger than the display, with and without
 * SA_AutoScroll; and how far MoveScreen() takes the large ones.  Fish 964
 * Angie calls it for its window; lxa took the box for a movement.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <graphics/modeid.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static void at(struct Screen *s)
{
    probe_ch(' '); probe_dec(s->LeftEdge); probe_ch(','); probe_dec(s->TopEdge);
}

static void vis(struct Screen *s, WORD x0, WORD y0, WORD x1, WORD y1)
{
    ScreenPosition(s, SPOS_MAKEVISIBLE, x0, y0, x1, y1);
    at(s);
}

static void screen(const char *name, ULONG id, WORD w, WORD h, BOOL autoscroll)
{
    static const WORD box[][4] = {
        { 1, 12, 100, 60 }, { 0, 0, 0, 0 }, { 10, 200, 90, 250 }, { 10, 100, 90, 130 }, { 10, 240, 90, 400 },
        { 10, 300, 90, 310 }, { 10, 20, 90, 30 }, { 500, 100, 630, 120 }, { 600, 100, 700, 120 }, { 700, 300, 790, 320 },
        { 0, 0, 2000, 2000 }, { 100, 100, 50, 50 }, { -50, -50, 20, 20 }, { 30, 500, 40, 600 }
    };
    static const WORD start[] = { 0, 60, 150, 400 };
    struct Screen *s;
    int i, k;

    P_SECTION(name);
    s = OpenScreenTags(NULL, SA_DisplayID, id, SA_Width, w, SA_Height, h, SA_Depth, 1, SA_AutoScroll, autoscroll,
                       SA_Title, (ULONG)"S", TAG_DONE);
    if (!s) {
        probe_s("no screen\n");
        return;
    }
    for (k = 0; k < 4; k++) {
        probe_s("from "); probe_dec(start[k]); probe_ch(':');
        for (i = 0; i < (int)(sizeof(box) / sizeof(box[0])); i++) {
            MoveScreen(s, -s->LeftEdge, start[k] - s->TopEdge);
            vis(s, box[i][0], box[i][1], box[i][2], box[i][3]);
        }
        probe_ch('\n');
    }
    MoveScreen(s, 0, -s->TopEdge);
    probe_s("moves:");
    for (i = 0; i < 4; i++) {
        static const WORD d[][2] = { { -100, -100 }, { -1000, -1000 }, { 50, 70 }, { 1000, 1000 } };

        MoveScreen(s, d[i][0], d[i][1]);
        at(s);
    }
    probe_s("\nin a row:");
    MoveScreen(s, 0, -s->TopEdge);
    for (i = 0; i < (int)(sizeof(box) / sizeof(box[0])); i++)
        vis(s, box[i][0], box[i][1], box[i][2], box[i][3]);
    probe_ch('\n');
    CloseScreen(s);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 39);
    GfxBase = OpenLibrary("graphics.library", 39);
    screen("hires 640x256", HIRES_KEY, 640, 256, FALSE);
    screen("hires 640x100", HIRES_KEY, 640, 100, FALSE);
    screen("hires 640x512", HIRES_KEY, 640, 512, FALSE);
    screen("hires 640x512 autoscroll", HIRES_KEY, 640, 512, TRUE);
    screen("hires 1000x256", HIRES_KEY, 1000, 256, FALSE);
    screen("hires 1000x400 autoscroll", HIRES_KEY, 1000, 400, TRUE);
    screen("lores lace 320x512", LORESLACE_KEY, 320, 512, FALSE);
    probe_flush();
    return 0;
}
