/*
 * Probe: which bitplanes console.device writes. The window is painted with
 * pen 3 first; then text, spaces, erase and scroll with several pens. Prints
 * the pens of one pixel row through the first cells of a line.
 * Fish 346 CassEti: spaces turn blue lines white, not grey.
 */
#include <intuition/intuition.h>
#include <devices/conunit.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct Window *w;
static struct IOStdReq *io;

static void put(const char *s)
{
    io->io_Command = CMD_WRITE;
    io->io_Data = (APTR)s;
    io->io_Length = -1;
    DoIO((struct IORequest *)io);
}

static void show(const char *what)
{
    WORD l, x;

    put("\x9b" "0 p");  /* cursor off */
    probe_s(what); probe_ch('\n');
    for (l = 0; l < 4; l++) {
        probe_s("  ");
        for (x = 0; x < 48; x++)
            probe_ch('0' + (char)(ReadPixel(w->RPort, w->BorderLeft + x, w->BorderTop + l * 8 + 3) & 3));
        probe_ch('\n');
    }
}

static void paint(void)
{
    SetAPen(w->RPort, 3);
    RectFill(w->RPort, w->BorderLeft, w->BorderTop, w->Width - w->BorderRight - 1, w->Height - w->BorderBottom - 1);
}

static void run(const char *name, const char *before, const char *text)
{
    struct MsgPort *mp;

    w = OpenWindowTags(NULL, WA_Left, 30, WA_Top, 20, WA_Width, 200, WA_Height, 50,
                       WA_Flags, WFLG_ACTIVATE | WFLG_DRAGBAR, TAG_END);
    mp = CreatePort(NULL, 0);
    io = (struct IOStdReq *)CreateExtIO(mp, sizeof(*io));
    if (!w || !io)
        return;
    io->io_Data = (APTR)w;
    io->io_Length = sizeof(struct Window);
    if (OpenDevice("console.device", 0, (struct IORequest *)io, 0))
        return;
    put("\x9b" "0 p");
    if (before)
        put(before);
    paint();
    put(text);
    show(name);
    CloseDevice((struct IORequest *)io);
    DeleteExtIO((struct IORequest *)io);
    DeletePort(mp);
    CloseWindow(w);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    P_SECTION("pens 1 on 0 from the start");
    run("text", NULL, "\x9b" "1;1HA A");
    run("erase to end of line", NULL, "\x9b" "1;1HA\x9b" "K");
    run("erase to end of display", NULL, "\x9b" "2;1HA\x9b" "J");
    run("form feed", NULL, "\x0c" "A");
    run("scroll up", NULL, "\x9b" "1;1HA\x9b" "S");
    run("scroll down", NULL, "\x9b" "1;1HA\x9b" "T");
    run("insert line", NULL, "\x9b" "2;1HA\x9b" "L");
    run("delete line", NULL, "\x9b" "2;1HA\x9b" "M");
    run("insert characters", NULL, "\x9b" "1;1HABC\x9b" "1;1H\x9b" "2@");
    run("delete characters", NULL, "\x9b" "1;1HABC\x9b" "1;1H\x9b" "2P");
    P_SECTION("other pens");
    run("pen 2 on 0", NULL, "\x9b" "1;1H\x9b" "32mA A");
    run("pen 1 on 2", NULL, "\x9b" "1;1H\x9b" "42mA A");
    run("inverse", NULL, "\x9b" "1;1H\x9b" "7mA A");
    run("pen 3, then back to 1", NULL, "\x9b" "1;1H\x9b" "33mA\x9b" "0mA A");
    run("pen 3 selected but not used", NULL, "\x9b" "1;1H\x9b" "33m\x9b" "0mA A");
    P_SECTION("pen 3 used before the paint");
    run("text", "\x9b" "33mA\x9b" "0m", "\x9b" "1;1HA A");
    run("erase to end of line", "\x9b" "33mA\x9b" "0m", "\x9b" "1;1HA\x9b" "K");
    run("text after form feed", "\x9b" "33mA\x9b" "0m\x0c", "\x9b" "1;1HA A");
    run("text after reset", "\x9b" "33mA\x1b" "c", "\x9b" "1;1HA A");
    run("text after erasing the display from home", "\x9b" "33mA\x9b" "0m\x9b" "1;1H\x9b" "J", "\x9b" "1;1HA A");
    run("text after erasing from the second line on", "\x9b" "33mA\x9b" "0m\x9b" "2;1H\x9b" "J", "\x9b" "1;1HA A");
    run("pen 3 still selected at the form feed", "\x9b" "33mA\x0c", "\x9b" "1;1HA\x9b" "0mA A");
    run("background 2 at the form feed", "\x9b" "42mA\x0c", "\x9b" "1;1HA\x9b" "0mA A");
    run("inverse and back, then form feed", "\x9b" "33;7mA\x9b" "0m\x0c", "\x9b" "1;1HA A");
    run("scroll after form feed", "\x9b" "33mA\x9b" "0m\x0c", "\x9b" "1;1HA\x9b" "S");
    probe_flush();
    return 0;
}
