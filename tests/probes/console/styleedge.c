/*
 * Probe: bold and italic console text at the edges of the text area and of
 * a run (Fish 597 FloatIcon: the border left of the first cell keeps its
 * pixels). The window is painted with pen 3 before each write; prints the
 * columns around the edge.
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

static struct Window *w;
static struct IOStdReq *io;

static void wr(const char *s)
{
    io->io_Command = CMD_WRITE;
    io->io_Data = (APTR)s;
    io->io_Length = -1;
    DoIO((struct IORequest *)io);
}

static void test(const char *name, const char *s, WORD x0, WORD n, WORD line)
{
    struct ConUnit *cu = (struct ConUnit *)io->io_Unit;
    WORD x, y;

    SetAPen(w->RPort, 3); SetDrMd(w->RPort, JAM1);
    RectFill(w->RPort, 2, 11, w->Width - 3, w->Height - 3);
    wr(s);
    probe_s(name); probe_ch('\n');
    for (y = -1; y < 9; y++) {
        probe_s("  ");
        for (x = 0; x < n; x++)
            probe_ch('0' + (char)(ReadPixel(w->RPort, x0 + x, cu->cu_YROrigin + line * 8 + y) & 3));
        probe_ch('\n');
    }
    wr("\x9b" "0m");
}

int main(void)
{
    struct MsgPort *port;
    struct ConUnit *cu;
    WORD l, r;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    /* inner width 163: 20 cells and 3 pixels */
    w = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 171, WA_Height, 60,
                       WA_Title, (ULONG)"edge", WA_DragBar, TRUE, TAG_END);
    if (!w)
        return 20;
    port = CreateMsgPort();
    io = (struct IOStdReq *)CreateIORequest(port, sizeof(struct IOStdReq));
    io->io_Data = (APTR)w;
    io->io_Length = sizeof(struct Window);
    if (OpenDevice((STRPTR)"console.device", CONU_STANDARD, (struct IORequest *)io, 0))
        return 20;
    cu = (struct ConUnit *)io->io_Unit;
    wr("\x9b" "0 p");
    l = cu->cu_XROrigin; r = cu->cu_XRExtant;
    probe_s("text area "); probe_dec(l); probe_s(" .. "); probe_dec(r); probe_ch('\n');
    test("bold italic, first cell", "\x9b" "2;1H\x9b" "1;3mMu", l - 6, 26, 1);
    test("italic, first cell", "\x9b" "2;1H\x9b" "3mMu", l - 6, 26, 1);
    test("bold italic, second cell", "\x9b" "2;2H\x9b" "1;3mMu", l, 26, 1);
    test("italic, second cell", "\x9b" "2;2H\x9b" "3mMu", l, 26, 1);
    test("bold italic, last cells", "\x9b" "2;19H\x9b" "1;3mTM", r - 18, 26, 1);
    test("italic, last cells", "\x9b" "2;19H\x9b" "3mTM", r - 18, 26, 1);
    test("bold, last cells", "\x9b" "2;19H\x9b" "1mTM", r - 18, 26, 1);
    test("two runs", "\x9b" "2;3H\x9b" "1;3mM\x9b" "33mM", l + 8, 26, 1);
    test("8-bit character in a bold run", "\x9b" "2;2H\x9b" "1m\xa9 C", l + 2, 30, 1);
    test("bold 8-bit characters only", "\x9b" "2;2H\x9b" "1m\xa9\xa9", l + 2, 30, 1);
    test("italic, 7-bit and 8-bit in turn", "\x9b" "2;2H\x9b" "3mM\xa9M\xc4T", l + 2, 46, 1);
    test("italic M M", "\x9b" "2;2H\x9b" "3mM M", l + 2, 46, 1);
    test("italic (c) M", "\x9b" "2;2H\x9b" "3m\xa9" " M", l + 2, 46, 1);
    test("italic (c)M", "\x9b" "2;2H\x9b" "3m\xa9" "M", l + 2, 46, 1);
    test("italic M(c) M", "\x9b" "2;2H\x9b" "3mM\xa9" " M", l + 2, 46, 1);
    test("italic M (c)M", "\x9b" "2;2H\x9b" "3mM \xa9" "M", l + 2, 46, 1);
    test("italic MM  M", "\x9b" "2;2H\x9b" "3mMM  M", l + 2, 46, 1);
    test("italic M(nbsp)M", "\x9b" "2;2H\x9b" "3mM\xa0" "M", l + 2, 46, 1);
    test("italic M-M", "\x9b" "2;2H\x9b" "3mM-M", l + 2, 46, 1);
    test("italic (c)-M", "\x9b" "2;2H\x9b" "3m\xa9" "-M", l + 2, 46, 1);
    test("italic M(c)-M", "\x9b" "2;2H\x9b" "3mM\xa9" "-M", l + 2, 46, 1);
    test("italic (c)(c)(c)M", "\x9b" "2;2H\x9b" "3m\xa9\xa9\xa9M", l + 2, 46, 1);
    test("plain 8-bit character", "\x9b" "2;2H\xa9 C", l + 2, 30, 1);
    wr("\x9b" "10x");
    test("left offset 10, bold italic, first cell", "\x9b" "2;1H\x9b" "1;3mMu", l, 26, 1);
    CloseDevice((struct IORequest *)io);
    CloseWindow(w);
    probe_flush();
    return 0;
}
