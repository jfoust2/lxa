/*
 * Probe: where IECLASS_POINTERPOS and relative mouse events put the pointer
 * on screens of different resolutions (IND_WRITEEVENT, as mouse tools and
 * tablet drivers do it).
 */
#include <string.h>
#include <exec/types.h>
#include <exec/io.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/displayinfo.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase = NULL;
static struct IOStdReq *in;
static struct Screen *s;

static void ev(const char *what, UBYTE cls, UWORD qual, WORD x, WORD y)
{
    static struct InputEvent ie;
    memset(&ie, 0, sizeof(ie));
    ie.ie_Class = cls; ie.ie_Code = cls == IECLASS_RAWMOUSE ? IECODE_NOBUTTON : 0;
    ie.ie_Qualifier = qual; ie.ie_X = x; ie.ie_Y = y;
    in->io_Command = IND_WRITEEVENT; in->io_Data = &ie; in->io_Length = sizeof(ie);
    DoIO((struct IORequest *)in);
    Delay(5);
    probe_s(what); probe_ch(' '); probe_dec(x); probe_ch(','); probe_dec(y);
    probe_s(": screen "); probe_dec(s->MouseX); probe_ch(','); probe_dec(s->MouseY);
    probe_s(" base "); probe_dec(IntuitionBase->MouseX); probe_ch(','); probe_dec(IntuitionBase->MouseY); probe_ch('\n');
}

static void one(const char *what, ULONG id, WORD w, WORD h)
{
    s = OpenScreenTags(NULL, SA_Width, w, SA_Height, h, SA_Depth, 2, SA_DisplayID, id, TAG_END);
    P_SECTION(what);
    if (!s) { probe_s("no screen\n"); return; }
    Delay(10);
    ev("position", IECLASS_POINTERPOS, 0, 120, 60);
    ev("position", IECLASS_POINTERPOS, 0, 121, 61);
    ev("move", IECLASS_RAWMOUSE, IEQUALIFIER_RELATIVEMOUSE, 2, 2);
    ev("move", IECLASS_RAWMOUSE, IEQUALIFIER_RELATIVEMOUSE, 1, 1);
    ev("move", IECLASS_RAWMOUSE, IEQUALIFIER_RELATIVEMOUSE, 1, 1);
    ev("move", IECLASS_RAWMOUSE, IEQUALIFIER_RELATIVEMOUSE, -1, -1);
    ev("move", IECLASS_RAWMOUSE, IEQUALIFIER_RELATIVEMOUSE, 20, 10);
    ev("move", IECLASS_RAWMOUSE, IEQUALIFIER_RELATIVEMOUSE, -20, -10);
    ev("position", IECLASS_POINTERPOS, 0, 40, 100);
    CloseScreen(s);
}

int main(void)
{
    struct MsgPort *port = CreatePort(NULL, 0);

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    in = (struct IOStdReq *)CreateExtIO(port, sizeof(struct IOStdReq));
    if (!IntuitionBase || !in || OpenDevice("input.device", 0, (struct IORequest *)in, 0))
        return 20;
    one("lores", LORES_KEY, 320, 200);
    one("lores lace", LORESLACE_KEY, 320, 400);
    one("hires", HIRES_KEY, 640, 200);
    one("hires lace", HIRESLACE_KEY, 640, 400);
    one("super hires", SUPER_KEY, 1280, 200);
    CloseDevice((struct IORequest *)in);
    probe_flush();
    return 0;
}
