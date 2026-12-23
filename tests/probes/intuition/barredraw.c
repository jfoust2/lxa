/*
 * Probe: does Intuition redraw a screen's title bar after the program
 * drew over it in the screen's RastPort?  A 1-plane custom screen with
 * SHOWTITLE; the bar area is filled with pen 0, then the pen-1 pixels of
 * rows 0..10 are counted after OpenWindow, ScreenToFront, MoveScreen and
 * ShowTitle(TRUE).  Fish 483 SetPWKeys draws its own title strip there and
 * slides its screen in with MoveScreen: lxa drew parts of the bar over it.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/rastport.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;
static struct Screen *s;

static void count(const char *label)
{
    LONG x, y, n = 0, row0 = 0, right = 0;
    for (y = 0; y <= 10; y++)
        for (x = 0; x < 640; x++)
            if (ReadPixel(&s->RastPort, x, y) == 1)
            {
                n++;
                if (y == 0) row0++;
                if (x >= 600) right++;
            }
    probe_s(label);
    probe_s(": pen-1 pixels in rows 0..10 "); probe_dec(n);
    probe_s(", in row 0 "); probe_dec(row0);
    probe_s(", in x >= 600 "); probe_dec(right);
    probe_ch('\n');
}

static void clear(void)
{
    SetAPen(&s->RastPort, 0);
    RectFill(&s->RastPort, 0, 0, 639, 10);
}

static int pass(UWORD type, WORD top, const char *label)
{
    struct NewScreen ns = { 0, 0, 640, 200, 1, 0, 1, HIRES, 0, NULL, NULL, NULL, NULL };
    struct NewWindow nw = { 0, 10, 640, 190, 0, 1, 0, BORDERLESS | ACTIVATE | RMBTRAP | NOCAREREFRESH,
                            NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
    struct Window *w;
    LONG i;

    ns.Type = type;
    ns.TopEdge = top;
    probe_s("-- "); probe_s(label); probe_ch('\n');
    s = OpenScreen(&ns);
    if (!s) return 1;
    count("bar as opened");
    /* the window opens ACTIVATE'd: is the bar redrawn after OpenWindow returns? */
    nw.Screen = s;
    w = OpenWindow(&nw);
    if (!w) { CloseScreen(s); return 1; }
    clear();
    Delay(10);
    count("cleared right after OpenWindow, 10 ticks later");
    clear();
    count("cleared after OpenWindow");
    ScreenToFront(s);
    Delay(2);
    count("after ScreenToFront");
    clear();
    for (i = 0; i < 4; i++)
        MoveScreen(s, 0, -1);
    Delay(2);
    count("after MoveScreen x4");
    clear();
    ShowTitle(s, TRUE);
    Delay(2);
    count("after ShowTitle(TRUE)");
    ActivateWindow(w);
    Delay(5);
    count("after ActivateWindow");
    CloseWindow(w);
    CloseScreen(s);
    return 0;
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase) return 20;
    pass(CUSTOMSCREEN | SHOWTITLE, 0, "SHOWTITLE");
    pass(CUSTOMSCREEN | SHOWTITLE | SCREENQUIET | SCREENBEHIND, 56, "SHOWTITLE | SCREENQUIET | SCREENBEHIND, top 56");
    pass(CUSTOMSCREEN | SCREENQUIET, 0, "SCREENQUIET");
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
