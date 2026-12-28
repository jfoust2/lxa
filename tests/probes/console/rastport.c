/*
 * Probe: what console.device does to the pens, the draw mode, the pen
 * position and the font of the window's RastPort: OpenDevice(), CMD_WRITE
 * and a pending CMD_READ (HandShake 2.20, Fish 449, draws its banner with
 * the window's RastPort after it has opened a console on it).
 */
#include <exec/io.h>
#include <devices/console.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/alib_protos.h>
#include "probe.h"

struct Library *IntuitionBase, *GfxBase;
static struct Window *w;
static struct IOStdReq *io;

static void rp(const char *when)
{
    struct RastPort *r = w->RPort;
    probe_s("  "); probe_s(when); probe_s(": fg "); probe_dec((UBYTE)r->FgPen); probe_s(" bg "); probe_dec((UBYTE)r->BgPen);
    probe_s(" ol "); probe_dec((UBYTE)r->AOlPen); probe_s(" dm "); probe_dec((UBYTE)r->DrawMode); probe_s(" mask "); probe_hex((UBYTE)r->Mask, 2);
    probe_s(" cp "); probe_dec(r->cp_x); probe_ch(','); probe_dec(r->cp_y);
    probe_s(" minterms "); probe_hex(r->minterms[0], 2); probe_ch(' '); probe_hex(r->minterms[1], 2);
    probe_s(" font "); probe_dec(r->TxHeight); probe_s(" style "); probe_dec(r->AlgoStyle); probe_s(" ptrn "); probe_dec(r->AreaPtrn != NULL);
    probe_ch('\n');
}
static void wr(char *s, LONG n)
{
    io->io_Command = CMD_WRITE; io->io_Data = s; io->io_Length = n; DoIO((struct IORequest *)io);
}

static void run(LONG unit, const char *name)
{
    static char buf[16];
    struct MsgPort *mp;
    struct IOStdReq *rd;

    P_SECTION(name);
    w = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 30, WA_Width, 300, WA_Height, 80, WA_Activate, TRUE, WA_DragBar, TRUE, TAG_END);
    mp = CreateMsgPort(); io = (struct IOStdReq *)CreateIORequest(mp, sizeof(*io)); rd = (struct IOStdReq *)CreateIORequest(mp, sizeof(*rd));
    rp("new window");
    io->io_Data = w; io->io_Length = sizeof(*w);
    probe_s("  open "); probe_dec(OpenDevice((STRPTR)"console.device", unit, (struct IORequest *)io, 0)); probe_ch('\n');
    rp("opened");
    wr("ab", 2); rp("text");
    SetAPen(w->RPort, 2); SetBPen(w->RPort, 3); SetDrMd(w->RPort, JAM1 | INVERSVID); Move(w->RPort, 50, 60);
    rp("set by hand");
    Delay(3); rp("a bit later");
    wr("cd", 2); rp("text");
    SetAPen(w->RPort, 2); SetBPen(w->RPort, 3); SetDrMd(w->RPort, JAM2 | INVERSVID); Move(w->RPort, 50, 60);
    CopyMem(io, rd, sizeof(*rd)); rd->io_Message.mn_ReplyPort = mp;
    rd->io_Command = CMD_READ; rd->io_Data = buf; rd->io_Length = 1; SendIO((struct IORequest *)rd);
    rp("read sent"); Delay(10); rp("read waiting");
    wr("\x9b" "33;42mx", 8); rp("pens 3 on 2 and text");
    wr("\x9b" "7;1my", 6); rp("inverse bold text");
    wr("\x9b" "0m", 3); rp("plain, no text");
    wr("\n", 1); rp("line feed");
    wr("\f", 1); rp("form feed");
    wr("\x9b" " p", 3); rp("cursor on");
    wr("\x9b" "0 p", 4); rp("cursor off");
    wr("", 0); rp("nothing");
    AbortIO((struct IORequest *)rd); WaitIO((struct IORequest *)rd); rp("read aborted");
    CloseDevice((struct IORequest *)io); rp("closed");
    DeleteIORequest((struct IORequest *)rd); DeleteIORequest((struct IORequest *)io); DeleteMsgPort(mp);
    CloseWindow(w);
}

int main(void)
{
    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    run(0, "unit 0");
    run(1, "unit 1 (character map)");
    CloseLibrary(GfxBase); CloseLibrary(IntuitionBase);
    return 0;
}
