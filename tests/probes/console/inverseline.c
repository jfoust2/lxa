/*
 * Probe: Fish 862 BEAV's screen setup through console.device on a
 * borderless 640x256 window - clear, an inverse (ESC[7m) status line of 80
 * characters on row 23 followed by two NUL bytes, then the cursor to 1;14.
 * Prints the cells of rows 1 and 23 that hold pens other than the plain
 * text/background pens of that row (cursor and stray cells).
 */
#include <exec/types.h>
#include <exec/io.h>
#include <devices/conunit.h>
#include <intuition/intuition.h>
#include <graphics/rastport.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static const char out1[] =
    "\x1b[24;1H\x1b[0m"
    "                                                                                "
    "\x1b[1;1H\x1b[0m\x1b[2J\x1b[23;1H\x1b[7m"
    "BEAV  I main         File:              [RW]    CURSOR=00000000, 1   HEX 8   0";
static const char out2[] = "\0\0\x1b[1;14H\x1b[1;14H";

static void write_con(struct IOStdReq *io, const char *s, LONG n)
{
    io->io_Command = CMD_WRITE;
    io->io_Data = (APTR)s;
    io->io_Length = n;
    DoIO((struct IORequest *)io);
}

static void dump_row(struct Window *w, struct ConUnit *cu, int row)
{
    int c, x, y, top = cu->cu_YROrigin + (row - 1) * cu->cu_YRSize;

    for (c = 0; c < 80; c++) {
        int n[8] = {0, 0, 0, 0, 0, 0, 0, 0}, other = 0;
        for (y = 0; y < 8; y++)
            for (x = 0; x < 8; x++) {
                LONG p = ReadPixel(w->RPort, cu->cu_XROrigin + c * 8 + x, top + y);
                if (p >= 0 && p < 8)
                    n[p]++;
            }
        /* plain cells hold pens 0 and 1 only: pens 2 or 3 are a cursor
         * or a stray block */
        other = n[2] + n[3];
        if (other) {
            probe_s("row "); probe_dec(row); probe_s(" col "); probe_dec(c + 1);
            probe_s(": pen0 "); probe_dec(n[0]); probe_s(" pen1 "); probe_dec(n[1]);
            probe_s(" pen2 "); probe_dec(n[2]); probe_s(" pen3 "); probe_dec(n[3]);
            probe_ch('\n');
        }
    }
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
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 0, WA_Width, 640, WA_Height, 256,
                       WA_Title, (ULONG)"inverseline",
                       WA_Flags, WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_BORDERLESS | WFLG_ACTIVATE,
                       TAG_END);
    if (!w)
        return 20;
    port = CreateMsgPort();
    io = (struct IOStdReq *)CreateIORequest(port, sizeof(struct IOStdReq));
    io->io_Data = (APTR)w;
    io->io_Length = sizeof(struct Window);
    if (OpenDevice((STRPTR)"console.device", CONU_STANDARD, (struct IORequest *)io, 0) == 0) {
        cu = (struct ConUnit *)io->io_Unit;
        write_con(io, out1, sizeof(out1) - 1);
        write_con(io, out2, sizeof(out2) - 1);
        Delay(25);
        P_SECTION("cells with pens 2/3 after BEAV's setup");
        dump_row(w, cu, 1);
        dump_row(w, cu, 23);
        P_LONG("cursor x", cu->cu_XCP);
        P_LONG("cursor y", cu->cu_YCP);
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
