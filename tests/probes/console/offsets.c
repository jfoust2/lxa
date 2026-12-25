/*
 * Probe: console.device text area with the program's own offsets and page
 * size, and in a GIMMEZEROZERO window.  Fish 186 SimCPM opens a RAW: window
 * and sends CSI 0x, 8y, 24t, 80u, H, J: 3.1 clears up to the window's right
 * and bottom borders, not over them.  Fish 347 Cursor writes into a
 * GIMMEZEROZERO window: on 3.1 its text starts at the inner area's corner.
 * The window is painted pen 3 before each sequence; the box of the pixels
 * that changed and the ConUnit fields are printed.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <devices/conunit.h>
#include <intuition/intuition.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;
static struct MsgPort *port;
static struct IOStdReq *io;

static void put(const char *s)
{
    io->io_Command = CMD_WRITE; io->io_Data = (APTR)s; io->io_Length = strlen(s);
    DoIO((struct IORequest *)io);
}

static void n(const char *l, LONG v) { probe_s(l); probe_dec(v); }

static void step(struct Window *w, const char *name, const char *seq)
{
    struct RastPort *rp = w->BorderRPort ? w->BorderRPort : w->RPort;
    struct ConUnit *cu = (struct ConUnit *)io->io_Unit;
    WORD x, y, x0 = -1, y0 = -1, x1 = -1, y1 = -1;

    SetAPen(rp, 3); SetDrMd(rp, JAM1);
    RectFill(rp, 0, 0, w->Width - 1, w->Height - 1);
    if (w->BorderRPort) {
        SetAPen(w->RPort, 3); SetDrMd(w->RPort, JAM1);
        RectFill(w->RPort, 0, 0, w->GZZWidth - 1, w->GZZHeight - 1);
    }
    put(seq);
    for (y = 0; y < w->Height; y++)
        for (x = 0; x < w->Width; x++)
            if (ReadPixel(&w->WScreen->RastPort, w->LeftEdge + x, w->TopEdge + y) != 3) {
                if (x0 < 0 || x < x0) x0 = x;
                if (y0 < 0) y0 = y;
                if (x > x1) x1 = x;
                y1 = y;
            }
    probe_s(name); n(": changed ", x0); n(",", y0); n("..", x1); n(",", y1);
    n(" | max ", cu->cu_XMax); n(",", cu->cu_YMax); n(" origin ", cu->cu_XROrigin); n(",", cu->cu_YROrigin);
    n(" extant ", cu->cu_XRExtant); n(",", cu->cu_YRExtant); n(" pos ", cu->cu_XCP); n(",", cu->cu_YCP);
    probe_ch('\n');
}

static void run(const char *name, ULONG flags, WORD width, WORD height)
{
    struct Window *w = OpenWindowTags(NULL, WA_Left, 8, WA_Top, 20, WA_Width, width, WA_Height, height,
                                      WA_Flags, flags | WFLG_ACTIVATE, TAG_END);

    P_SECTION(name);
    if (!w)
        return;
    Delay(5);
    io->io_Data = w; io->io_Length = sizeof(struct Window);
    if (OpenDevice("console.device", CONU_STANDARD, (struct IORequest *)io, 0) == 0) {
        put("\x9b" "0 p");
        step(w, "form feed", "\f");
        step(w, "write X", "X");
        step(w, "home, write X", "\x9bH" "X");
        step(w, "row 2 column 3, erase display", "\x9b" "2;3H" "\x9bJ");
        step(w, "erase line", "\x9bK");
        step(w, "left offset 0", "\x9b" "0x");
        step(w, "top offset 8", "\x9b" "8y");
        step(w, "page length 24", "\x9b" "24t");
        step(w, "line length 80", "\x9b" "80u");
        step(w, "home, erase display", "\x9bH" "\x9bJ");
        step(w, "form feed", "\f");
        step(w, "home, erase line", "\x9bH" "\x9bK");
        step(w, "write X", "X");
        step(w, "page length 3, line length 10, home, erase display", "\x9b" "3t" "\x9b" "10u" "\x9bH" "\x9bJ");
        step(w, "form feed", "\f");
        step(w, "row 9 column 99, write X", "\x9b" "9;99H" "X");
        step(w, "offsets 20,30, home, erase display", "\x9b" "20x" "\x9b" "30y" "\x9bH" "\x9bJ");
        step(w, "all automatic, form feed", "\x9bx" "\x9by" "\x9bt" "\x9bu" "\f");
        step(w, "reset", "\x1b" "c");
        put("\x9b" "0 p");             /* the reset turned the cursor on */
        step(w, "home, erase display", "\x9bH" "\x9bJ");
        step(w, "left offset 4 only, form feed", "\x9b" "4x" "\f");
        step(w, "left offset 20 only, form feed", "\x9b" "20x" "\f");
        step(w, "left offset automatic, top offset 3, form feed", "\x9bx" "\x9b" "3y" "\f");
        step(w, "top offset 16, form feed", "\x9b" "16y" "\f");
        step(w, "top offset 24, form feed", "\x9b" "24y" "\f");
        step(w, "top offset 40, form feed", "\x9b" "40y" "\f");
        step(w, "top offset automatic, page length 3, form feed", "\x9by" "\x9b" "3t" "\f");
        step(w, "page length automatic, line length 10, form feed", "\x9bt" "\x9b" "10u" "\f");
        step(w, "line length 99, form feed", "\x9b" "99u" "\f");
        step(w, "line length automatic, form feed", "\x9bu" "\f");
        CloseDevice((struct IORequest *)io);
    }
    CloseWindow(w);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    port = CreatePort(NULL, 0);
    io = (struct IOStdReq *)CreateExtIO(port, sizeof(struct IOStdReq));
    if (!IntuitionBase || !GfxBase || !io)
        return 20;
    run("plain window with size gadget", WFLG_DRAGBAR | WFLG_SIZEGADGET, 163, 72);
    run("GIMMEZEROZERO window", WFLG_DRAGBAR | WFLG_SIZEGADGET | WFLG_GIMMEZEROZERO, 163, 72);
    run("borderless", WFLG_BORDERLESS, 163, 72);
    probe_flush();
    return 0;
}
