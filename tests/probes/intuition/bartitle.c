/*
 * Probe: the screen bar after ShowTitle(FALSE) where no backdrop window
 * covers it: does a new screen title show (Fish 517 Hex)? Prints the
 * number of text pixels in the bar and a checksum for several ways to
 * change the title.
 */
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/gfx.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct Screen *scr;

static void show(const char *what)
{
    ULONG sum = 0;
    WORD x, y, n[4] = { 0, 0, 0, 0 };

    Delay(8);
    for (y = 0; y < 11; y++)
        for (x = 0; x < 320; x++) {
            LONG p = ReadPixel(&scr->RastPort, x, y) & 3;
            sum = sum * 5 + p;
            n[p]++;
        }
    probe_s(what); probe_ch(':');
    for (x = 0; x < 4; x++) { probe_ch(' '); probe_dec(n[x]); }
    probe_ch(' '); probe_hex(sum, 8); probe_ch('\n');
}

static struct Window *win(const char *title, WORD top, ULONG flags)
{
    return OpenWindowTags(NULL, WA_Left, 20, WA_Top, top, WA_Width, 120, WA_Height, 30,
                          WA_CustomScreen, (ULONG)scr, WA_Flags, flags,
                          title ? WA_ScreenTitle : TAG_IGNORE, (ULONG)title, TAG_END);
}

static void run(const char *name, ULONG showtitle)
{
    struct Window *a, *b, *c;

    P_SECTION(name);
    scr = OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200, SA_Depth, 2, SA_Title, (ULONG)"Default",
                         SA_DisplayID, 0x8000, SA_ShowTitle, showtitle, TAG_END);
    if (!scr)
        return;
    show("open");
    ShowTitle(scr, FALSE);
    show("ShowTitle(FALSE)");
    a = win("First window", 40, WFLG_ACTIVATE);
    show("active window with a title");
    SetWindowTitles(a, (UBYTE *)-1, (UBYTE *)"Changed title");
    show("SetWindowTitles");
    b = win("Second window", 80, WFLG_ACTIVATE);
    show("second active window");
    ActivateWindow(a);
    show("ActivateWindow first");
    ActivateWindow(b);
    show("ActivateWindow second");
    CloseWindow(a);
    show("closed the inactive one");
    c = win(NULL, 0, 0);
    show("window over the bar");
    CloseWindow(c);
    show("closed it");
    c = win("Backdrop", 0, WFLG_BACKDROP | WFLG_BORDERLESS);
    show("backdrop window over a part of the bar");
    SetWindowTitles(b, (UBYTE *)-1, (UBYTE *)"Behind the backdrop");
    show("SetWindowTitles");
    CloseWindow(c);
    show("closed the backdrop window");
    ShowTitle(scr, TRUE);
    show("ShowTitle(TRUE)");
    CloseWindow(b);
    show("closed all");
    CloseScreen(scr);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 39);
    GfxBase = OpenLibrary("graphics.library", 39);
    if (!IntuitionBase || !GfxBase)
        return 20;
    run("title shown", TRUE);
    run("opened with SA_ShowTitle FALSE", FALSE);
    probe_flush();
    return 0;
}
