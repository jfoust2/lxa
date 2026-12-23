/*
 * Probe: bold/italic glyphs overhang into the next cell.  Fish 597 FloatIcon
 * writes "ESC[3;1mMust be run under the WorkBench!ESC[0m": on 3.1 the 'M'
 * keeps all its pixels.  Prints, for three strings, the pen 1 pixel count of
 * the first two cells: a run in one style, a style change after the first
 * character (bold italic -> plain), and the same with an explicit cursor
 * position for the second character.
 */
#include <exec/types.h>
#include <exec/io.h>
#include <devices/conunit.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/alib_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static void wr(struct IOStdReq *io, const char *s)
{
    io->io_Command = CMD_WRITE;
    io->io_Data = (APTR)s;
    io->io_Length = -1;
    DoIO((struct IORequest *)io);
}

static void cells(struct Window *w, struct ConUnit *cu, const char *label)
{
    int c, x, y;

    probe_s(label);
    for (c = 0; c < 3; c++) {
        LONG n = 0;
        for (y = 0; y < cu->cu_YRSize; y++)
            for (x = 0; x < cu->cu_XRSize; x++)
                if (ReadPixel(w->RPort, cu->cu_XROrigin + c * cu->cu_XRSize + x,
                              cu->cu_YROrigin + y) == 1)
                    n++;
        probe_s(" cell");
        probe_dec(c);
        probe_s("=");
        probe_dec(n);
    }
    probe_ch('\n');
}

int main(void)
{
    struct Window *w;
    struct MsgPort *port;
    struct IOStdReq *io;
    struct ConUnit *cu;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 400, WA_Height, 100,
                       WA_Title, (ULONG)"styleoverhang", WA_DragBar, TRUE, TAG_END);
    if (!w)
        return 20;
    port = CreateMsgPort();
    io = (struct IOStdReq *)CreateIORequest(port, sizeof(struct IOStdReq));
    io->io_Data = (APTR)w;
    io->io_Length = sizeof(struct Window);
    if (OpenDevice((STRPTR)"console.device", CONU_STANDARD, (struct IORequest *)io, 0) == 0) {
        cu = (struct ConUnit *)io->io_Unit;
        P_SECTION("pen 1 pixels per cell");
        wr(io, "\x9b" "0 p\x9b" "H\x9b" "J\x9b" "3;1mMus\x9b" "0m");
        cells(w, cu, "run 'Mus' bold italic:");
        wr(io, "\x9b" "H\x9b" "J\x9b" "3;1mM\x9b" "0mus");
        cells(w, cu, "'M' bold italic, 'us' plain:");
        wr(io, "\x9b" "H\x9b" "J\x9b" "3;1mM\x9b" "1;2Hus\x9b" "0m");
        cells(w, cu, "'M', cursor to 1;2, 'us':");
        wr(io, "\x9b" "H\x9b" "J\x9b" "3;1mM");
        wr(io, "us\x9b" "0m");
        cells(w, cu, "'M' and 'us' in two writes:");
        CloseDevice((struct IORequest *)io);
    } else
        probe_s("OpenDevice failed\n");
    DeleteIORequest((struct IORequest *)io);
    DeleteMsgPort(port);
    CloseWindow(w);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
