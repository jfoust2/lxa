/*
 * Probe: the console cursor of a window that is not the active one.
 * MRBackup 2.1 (Fish 129) has a console window ("Progress Report") and
 * activates its control window; on 3.1 the console's cursor is then a
 * dithered block.  Prints the cursor's character cell (8x8, pens) while the
 * window is active, after another window was activated, after text was
 * written while inactive, and after the window is active again.
 */
#include <exec/types.h>
#include <exec/io.h>
#include <devices/conunit.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include <clib/alib_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;
static struct IOStdReq *io;
static struct ConUnit *cu;
static struct Window *w;

static void wr(const char *s)
{
    io->io_Command = CMD_WRITE;
    io->io_Data = (APTR)s;
    io->io_Length = -1;
    DoIO((struct IORequest *)io);
}

/* the cells at the cursor and left of it */
static void cell(const char *label)
{
    WORD x0 = cu->cu_XROrigin + cu->cu_XCP * cu->cu_XRSize, y0 = cu->cu_YROrigin + cu->cu_YCP * cu->cu_YRSize;
    WORD x, y;

    P_SECTION(label);
    probe_s("cursor at "); probe_dec(cu->cu_XCP); probe_ch(','); probe_dec(cu->cu_YCP); probe_ch('\n');
    for (y = 0; y < cu->cu_YRSize; y++) {
        for (x = -cu->cu_XRSize; x < cu->cu_XRSize; x++) {
            if (x == 0) probe_ch(' ');
            probe_ch(x0 + x < 0 ? '.' : '0' + (char)ReadPixel(w->RPort, x0 + x, y0 + y));
        }
        probe_ch('\n');
    }
}

int main(void)
{
    struct Window *w2;
    struct MsgPort *port;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 300, WA_Height, 60,
                       WA_Title, (ULONG)"inactivecursor", WA_DragBar, TRUE, WA_Activate, TRUE,
                       TAG_DONE);
    w2 = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 100, WA_Width, 300, WA_Height, 40,
                        WA_Title, (ULONG)"other", WA_DragBar, TRUE, TAG_DONE);
    port = CreatePort(NULL, 0);
    io = (struct IOStdReq *)CreateExtIO(port, sizeof(struct IOStdReq));
    if (!w || !w2 || !port || !io)
        return 20;
    io->io_Data = (APTR)w;
    io->io_Length = sizeof(struct Window);
    if (OpenDevice("console.device", CONU_STANDARD, (struct IORequest *)io, 0))
        return 20;
    cu = (struct ConUnit *)io->io_Unit;

    ActivateWindow(w);
    Delay(10);
    wr("ab");
    cell("active");
    ActivateWindow(w2);
    Delay(10);
    cell("other window active");
    wr("c");
    cell("written while inactive");
    wr("\x9b" "7mD\x9b" "0m");
    cell("after an inverse character, inactive");
    wr("\x9b" "0 p");
    cell("cursor off, inactive");
    wr("\x9b" " p");
    cell("cursor on, inactive");
    ActivateWindow(w);
    Delay(10);
    cell("active again");
    wr("\x9b" "0 p");
    ActivateWindow(w2);
    Delay(10);
    ActivateWindow(w);
    Delay(10);
    wr("\x9b" " p");
    cell("cursor off across a deactivation, then on");

    /* is the dither aligned to the screen or to the window? */
    MoveWindow(w, 1, 0);
    Delay(10);
    ActivateWindow(w2);
    Delay(10);
    cell("inactive, window one pixel to the right");
    MoveWindow(w, 0, 1);
    Delay(10);
    cell("inactive, one pixel right and down");

    CloseDevice((struct IORequest *)io);
    DeleteExtIO((struct IORequest *)io);
    DeletePort(port);
    CloseWindow(w2);
    CloseWindow(w);
    probe_flush();
    return 0;
}
