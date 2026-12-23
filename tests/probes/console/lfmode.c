/*
 * Probe: does a line feed return to column 0 on a freshly opened
 * console.device unit?  Fish 597 FloatIcon (JForth) writes its text with
 * bare "\n".  Writes "abc\ndef" to units CONU_STANDARD, CONU_CHARMAP and
 * CONU_SNIPMAP and prints the cursor; then the same after ESC[20l and
 * ESC[20h on a standard unit.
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

static void wr(struct IOStdReq *io, const char *s)
{
    io->io_Command = CMD_WRITE;
    io->io_Data = (APTR)s;
    io->io_Length = -1;
    DoIO((struct IORequest *)io);
}

static void one(struct Window *w, LONG unitnum, const char *pre, const char *label)
{
    struct MsgPort *port = CreateMsgPort();
    struct IOStdReq *io = (struct IOStdReq *)CreateIORequest(port, sizeof(struct IOStdReq));
    struct ConUnit *cu;

    io->io_Data = (APTR)w;
    io->io_Length = sizeof(struct Window);
    if (OpenDevice((STRPTR)"console.device", unitnum, (struct IORequest *)io, 0) == 0) {
        cu = (struct ConUnit *)io->io_Unit;
        wr(io, "\x9b" "H\x9b" "J");
        if (pre)
            wr(io, pre);
        wr(io, "abc\ndef");
        probe_s(label);
        probe_s(": x ");
        probe_dec(cu->cu_XCP);
        probe_s(" y ");
        probe_dec(cu->cu_YCP);
        probe_ch('\n');
        CloseDevice((struct IORequest *)io);
    } else {
        probe_s(label);
        probe_s(": OpenDevice failed\n");
    }
    DeleteIORequest((struct IORequest *)io);
    DeleteMsgPort(port);
}

int main(void)
{
    struct Window *w;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    if (!IntuitionBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 400, WA_Height, 100,
                       WA_Title, (ULONG)"lfmode", WA_DragBar, TRUE, WA_SizeGadget, TRUE,
                       TAG_END);
    if (!w)
        return 20;
    P_SECTION("abc LF def on a fresh unit");
    one(w, CONU_STANDARD, NULL, "standard");
    one(w, CONU_CHARMAP, NULL, "charmap");
    one(w, CONU_SNIPMAP, NULL, "snipmap");
    P_SECTION("after a mode change");
    one(w, CONU_STANDARD, "\x9b" "20l", "standard ESC[20l");
    one(w, CONU_STANDARD, "\x9b" "20h", "standard ESC[20h");
    CloseWindow(w);
    CloseLibrary(IntuitionBase);
    return 0;
}
