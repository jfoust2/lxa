/*
 * Probe (Phase 253): where the pointer goes when a program sends
 * IECLASS_RAWMOUSE events with and without IEQUALIFIER_RELATIVEMOUSE.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/intuition.h>
#include "../probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;
struct IntuitionBase *IntuitionBase;
static struct IOStdReq *io;

static void send(const char *what, int cl, int code, int qual, int x, int y)
{
    static struct InputEvent ev;
    ev.ie_Class = cl; ev.ie_SubClass = 0; ev.ie_Code = code; ev.ie_Qualifier = qual; ev.ie_X = x; ev.ie_Y = y;
    io->io_Command = IND_WRITEEVENT; io->io_Flags = 0; io->io_Length = sizeof(ev); io->io_Data = (APTR)&ev;
    DoIO((struct IORequest *)io); Delay(4);
    probe_s(what); probe_s(": pointer "); probe_dec(IntuitionBase->MouseX); probe_ch(','); probe_dec(IntuitionBase->MouseY); probe_ch('\n');
}

int main(void)
{
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    {
        static struct TagItem st[] = { { SA_Width, 640 }, { SA_Height, 200 }, { SA_Depth, 2 }, { SA_DisplayID, 0x8000 }, { TAG_DONE } };
        OpenScreenTagList(NULL, st);
    }
    io = (struct IOStdReq *)CreateIORequest(CreateMsgPort(), sizeof(*io));
    OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)io, 0);
    send("pointerpos 200,100", IECLASS_POINTERPOS, IECODE_NOBUTTON, 0, 200, 100);
    send("move 20,10 without the flag", IECLASS_RAWMOUSE, IECODE_NOBUTTON, 0, 20, 10);
    send("button down 0,0 without the flag", IECLASS_RAWMOUSE, IECODE_LBUTTON, 0, 0, 0);
    send("button up 30,40 without the flag", IECLASS_RAWMOUSE, IECODE_LBUTTON | IECODE_UP_PREFIX, 0, 30, 40);
    send("pointerpos 200,100", IECLASS_POINTERPOS, IECODE_NOBUTTON, 0, 200, 100);
    send("move 20,10", IECLASS_RAWMOUSE, IECODE_NOBUTTON, IEQUALIFIER_RELATIVEMOUSE, 20, 10);
    send("button down 4,2", IECLASS_RAWMOUSE, IECODE_LBUTTON, IEQUALIFIER_RELATIVEMOUSE, 4, 2);
    send("button up -4,-2", IECLASS_RAWMOUSE, IECODE_LBUTTON | IECODE_UP_PREFIX, IEQUALIFIER_RELATIVEMOUSE, -4, -2);
    return 0;
}
