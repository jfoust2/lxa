/*
 * Probe: where is the cursor after a character was written into the last
 * column of a console line, and what do LF, CR, BS, TAB, a style change and
 * a further character do from there?  Fish 527 PicBase writes a line that
 * exactly fills its information window and then "\n"; AmigaOS 3.1 shows no
 * empty line after it.
 */
#include <exec/types.h>
#include <exec/io.h>
#include <devices/conunit.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/alib_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
static struct IOStdReq *io;
static struct ConUnit *cu;
static char line[200];

static void wr(const char *s, LONG len)
{
    io->io_Command = CMD_WRITE;
    io->io_Data = (APTR)s;
    io->io_Length = len;
    DoIO((struct IORequest *)io);
}

static void pos(const char *label)
{
    probe_s(label);
    probe_s(": x ");
    probe_dec(cu->cu_XCP);
    probe_s(" y ");
    probe_dec(cu->cu_YCP);
    probe_ch('\n');
}

/* home, clear, write n characters, then the tail; print the cursor */
static void one(const char *label, LONG n, const char *tail)
{
    wr("\x9b" "H\x9b" "J", -1);
    wr(line, n);
    if (tail)
        wr(tail, -1);
    pos(label);
}

int main(void)
{
    struct Window *w;
    struct MsgPort *port;
    LONG full, i;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    if (!IntuitionBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 400, WA_Height, 100,
                       WA_Title, (ULONG)"lastcol", WA_DragBar, TRUE, WA_SizeGadget, TRUE,
                       TAG_END);
    if (!w)
        return 20;
    port = CreateMsgPort();
    io = (struct IOStdReq *)CreateIORequest(port, sizeof(struct IOStdReq));
    io->io_Data = (APTR)w;
    io->io_Length = sizeof(struct Window);
    if (OpenDevice((STRPTR)"console.device", CONU_STANDARD, (struct IORequest *)io, 0) != 0)
        return 20;
    cu = (struct ConUnit *)io->io_Unit;
    for (i = 0; i < (LONG)sizeof(line); i++)
        line[i] = 'a' + (i % 26);
    full = cu->cu_XMax + 1;

    P_SECTION("geometry");
    probe_s("XMax ");
    probe_dec(cu->cu_XMax);
    probe_s(" YMax ");
    probe_dec(cu->cu_YMax);
    probe_ch('\n');

    P_SECTION("a full line, then");
    one("one short", full - 1, NULL);
    one("one short LF", full - 1, "\n");
    one("nothing", full, NULL);
    one("LF", full, "\n");
    one("LF LF", full, "\n\n");
    one("CR", full, "\r");
    one("CR LF", full, "\r\n");
    one("BS", full, "\b");
    one("TAB", full, "\t");
    one("x", full, "x");
    one("style LF", full, "\x9b" "1m\n");
    one("style x", full, "\x9b" "0mx");
    one("cursor left", full, "\x9b" "D");
    one("cursor up", full, "\x9b" "A");
    one("cursor down", full, "\x9b" "B");
    one("erase line", full, "\x9b" "K");
    one("erase line LF", full, "\x9b" "K\n");
    one("position LF", full, "\x9b" "2;1H\n");
    one("cursor down LF", full, "\x9b" "B\n");
    one("cursor up LF", full, "\x9b" "A\n");
    one("CR CR LF", full, "\r\r\n");
    one("TAB LF", full, "\t\n");
    one("LF BS", full, "\n\b");
    one("x BS", full, "x\b");
    one("x BS BS", full, "x\b\b");
    one("BS LF", full, "\b\n");
    one("BS x", full, "\bx");
    one("one over", full + 1, NULL);
    one("one over LF", full + 1, "\n");

    P_SECTION("a short line, then");
    one("LF BS", 3, "\n\b");
    one("LF cursor left", 3, "\n\x9b" "D");
    one("CR BS", 3, "\r\b");

    P_SECTION("two full lines, then");
    one("nothing", 2 * full, NULL);
    one("LF", 2 * full, "\n");

    P_SECTION("LF mode on (ESC[20h), a full line, then");
    wr("\x9b" "20h", -1);
    one("nothing", full, NULL);
    one("LF", full, "\n");
    one("x", full, "x");

    P_SECTION("in two writes");
    wr("\x9b" "H\x9b" "J", -1);
    wr(line, full);
    pos("after the line");
    wr("\n", 1);
    pos("after LF");

    CloseDevice((struct IORequest *)io);
    DeleteIORequest((struct IORequest *)io);
    DeleteMsgPort(port);
    CloseWindow(w);
    CloseLibrary(IntuitionBase);
    probe_flush();
    return 0;
}
