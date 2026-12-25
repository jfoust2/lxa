/*
 * Probe: when does console.device show its cursor?  Fish 40 AmigaHost opens
 * the device on its window and waits without writing anything: 3.1 already
 * shows the cursor.  After each step the pixels that differ from the
 * background are counted in the window's inner area with their bounding box.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <devices/conunit.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static void look(struct Window *w, const char *what)
{
    WORD x, y, x0 = -1, y0 = -1, x1 = -1, y1 = -1, n = 0, pen = 0;

    for (y = w->BorderTop; y < w->Height - w->BorderBottom; y++)
        for (x = w->BorderLeft; x < w->Width - w->BorderRight; x++) {
            LONG p = ReadPixel(w->RPort, x, y);
            if (p == 0)
                continue;
            n++; pen = p;
            if (x0 < 0 || x < x0) x0 = x;
            if (y0 < 0) y0 = y;
            if (x > x1) x1 = x;
            y1 = y;
        }
    probe_s(what); probe_s(": "); probe_dec(n); probe_s(" pixels, pen "); probe_dec(pen);
    probe_s(" at "); probe_dec(x0); probe_ch(','); probe_dec(y0); probe_s(".."); probe_dec(x1); probe_ch(','); probe_dec(y1);
    probe_ch('\n');
}

static void run(const char *name, ULONG unit, ULONG flags, ULONG active)
{
    struct MsgPort *port = CreatePort(NULL, 0);
    struct IOStdReq *io = (struct IOStdReq *)CreateExtIO(port, sizeof(struct IOStdReq));
    struct Window *w = OpenWindowTags(NULL, WA_Left, 10, WA_Top, 20, WA_Width, 200, WA_Height, 60,
                                      WA_Flags, flags, WA_Activate, active, TAG_END);

    P_SECTION(name);
    if (!w || !io)
        return;
    Delay(10);
    look(w, "window open");
    io->io_Data = w;
    io->io_Length = sizeof(struct Window);
    probe_s("OpenDevice "); probe_dec(OpenDevice("console.device", unit, (struct IORequest *)io, 0)); probe_ch('\n');
    look(w, "device open");
    Delay(20);
    look(w, "20 ticks later");
    io->io_Command = CMD_WRITE; io->io_Data = "ab"; io->io_Length = 2;
    DoIO((struct IORequest *)io);
    look(w, "after writing ab");
    io->io_Command = CMD_WRITE; io->io_Data = "\x9b" "0 p"; io->io_Length = 4;
    DoIO((struct IORequest *)io);
    look(w, "cursor off");
    CloseDevice((struct IORequest *)io);
    look(w, "device closed");
    CloseWindow(w);

    /* the cursor of a device that is closed without a write */
    w = OpenWindowTags(NULL, WA_Left, 10, WA_Top, 20, WA_Width, 200, WA_Height, 60,
                       WA_Flags, flags, WA_Activate, active, TAG_END);
    if (w) {
        Delay(10);
        SetAPen(w->RPort, 3);
        RectFill(w->RPort, w->BorderLeft, w->BorderTop, w->BorderLeft + 3, w->BorderTop + 3);
        RectFill(w->RPort, 20, 12, 21, 13);
        RectFill(w->RPort, 60, 13, 61, 14);
        RectFill(w->RPort, 100, 40, 101, 41);
        look(w, "4x4 and three 2x2 of pen 3 drawn first");
        io->io_Data = w; io->io_Length = sizeof(struct Window);
        OpenDevice("console.device", unit, (struct IORequest *)io, 0);
        Delay(5);
        look(w, "device open");
        CloseDevice((struct IORequest *)io);
        look(w, "device closed");
        CloseWindow(w);
    }
    DeleteExtIO((struct IORequest *)io);
    DeletePort(port);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    run("standard unit, active window", CONU_STANDARD, WFLG_DRAGBAR | WFLG_CLOSEGADGET, TRUE);
    run("standard unit, inactive window", CONU_STANDARD, WFLG_DRAGBAR, FALSE);
    run("standard unit, borderless", CONU_STANDARD, WFLG_BORDERLESS, TRUE);
    run("character map unit", CONU_CHARMAP, WFLG_DRAGBAR, TRUE);
    run("snip map unit", CONU_SNIPMAP, WFLG_DRAGBAR, TRUE);
    probe_flush();
    return 0;
}
