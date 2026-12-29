/*
 * Probe: which window's menu the right mouse button opens, and what the
 * windows hear about it: with a requester in the active window (ChartMaster
 * shows its errors that way), with an active window that has no menu, with
 * WFLG_RMBTRAP, inside and outside the window.
 */
#include <string.h>
#include <exec/types.h>
#include <exec/io.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase = NULL;
static struct IOStdReq *in;
static struct Screen *s;
static struct Window *w1, *w2;

static void ev(UBYTE cls, UWORD code, UWORD qual, WORD x, WORD y)
{
    static struct InputEvent ie;
    memset(&ie, 0, sizeof(ie));
    ie.ie_Class = cls; ie.ie_Code = code; ie.ie_Qualifier = qual;
    ie.ie_X = x; ie.ie_Y = y;
    in->io_Command = IND_WRITEEVENT; in->io_Data = &ie; in->io_Length = sizeof(ie);
    DoIO((struct IORequest *)in);
    Delay(5);
}

static struct IntuiText t1 = { 0, 1, JAM2, 2, 1, NULL, (UBYTE *)"One", NULL };
static struct MenuItem i1 = { NULL, 0, 0, 80, 60, ITEMTEXT | ITEMENABLED | HIGHCOMP, 0, &t1, NULL, 0, NULL, 0 };
static struct Menu menu = { NULL, 0, 0, 60, 10, MENUENABLED, (BYTE *)"Menu", &i1, 0, 0, 0, 0 };

static void drain(BOOL show)
{
    struct Window *w[2];
    struct IntuiMessage *m;
    WORD i;
    w[0] = w1; w[1] = w2;
    for (i = 0; i < 2; i++)
        while (w[i] && (m = (struct IntuiMessage *)GetMsg(w[i]->UserPort)) != NULL) {
            if (show) {
                probe_s(i ? "  w2 " : "  w1 ");
                switch (m->Class) {
                case IDCMP_MENUPICK: probe_s("MENUPICK"); break;
                case IDCMP_MOUSEBUTTONS: probe_s("MOUSEBUTTONS"); break;
                case IDCMP_ACTIVEWINDOW: probe_s("ACTIVE"); break;
                case IDCMP_INACTIVEWINDOW: probe_s("INACTIVE"); break;
                default: probe_hex(m->Class, 8); break;
                }
                probe_ch(' '); probe_hex(m->Code, 4); probe_ch('\n');
            }
            ReplyMsg((struct Message *)m);
        }
}

/* press at (x,y), let go there, or over the first item when a menu is open */
static void press(const char *what, WORD x, WORD y)
{
    drain(FALSE);
    probe_s(what); probe_ch('\n');
    ev(IECLASS_POINTERPOS, 0, 0, x, y * 2);      /* 640x400 units */
    ev(IECLASS_RAWMOUSE, IECODE_RBUTTON, IEQUALIFIER_RBUTTON | IEQUALIFIER_RELATIVEMOUSE, 0, 0);
    probe_s(w1->Flags & WFLG_MENUSTATE ? "  menu state w1" : "  no menu state w1");
    probe_s(w2 && (w2->Flags & WFLG_MENUSTATE) ? " w2\n" : "\n");
    drain(TRUE);
    probe_s("  released\n");
    ev(IECLASS_POINTERPOS, 0, IEQUALIFIER_RBUTTON, 20, 10);
    ev(IECLASS_RAWMOUSE, IECODE_NOBUTTON, IEQUALIFIER_RBUTTON | IEQUALIFIER_RELATIVEMOUSE, 0, 10);
    ev(IECLASS_RAWMOUSE, IECODE_NOBUTTON, IEQUALIFIER_RBUTTON | IEQUALIFIER_RELATIVEMOUSE, 0, 10);
    ev(IECLASS_RAWMOUSE, IECODE_RBUTTON | IECODE_UP_PREFIX, IEQUALIFIER_RELATIVEMOUSE, 0, 0);
    Delay(5);
    drain(TRUE);
}

static struct Window *win(WORD y, ULONG flags)
{
    struct Window *w = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Left, 100, WA_Top, y, WA_Width, 300, WA_Height, 60,
                          WA_Flags, flags | WFLG_ACTIVATE | WFLG_DRAGBAR | WFLG_NOCAREREFRESH,
                          WA_IDCMP, IDCMP_MENUPICK | IDCMP_MOUSEBUTTONS | IDCMP_ACTIVEWINDOW | IDCMP_INACTIVEWINDOW, TAG_END);
    Delay(8);
    return w;
}

int main(void)
{
    struct MsgPort *port = CreatePort(NULL, 0);
    static struct Requester r;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    in = (struct IOStdReq *)CreateExtIO(port, sizeof(struct IOStdReq));
    if (!IntuitionBase || !in || OpenDevice("input.device", 0, (struct IORequest *)in, 0))
        return 20;
    s = OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200, SA_Depth, 2, SA_DisplayID, 0x8000, SA_Title, (ULONG)"menureq", TAG_END);
    if (!s || !(w1 = win(30, 0)))
        return 20;
    SetMenuStrip(w1, &menu);

    P_SECTION("one window with a menu");
    press("title bar", 20, 5);
    press("in the window", 200, 60);
    press("beside the window", 500, 150);

    P_SECTION("a requester in it");
    InitRequester(&r);
    r.LeftEdge = 20; r.TopEdge = 15; r.Width = 100; r.Height = 30; r.BackFill = 1;
    P_BOOL("Request", Request(&r, w1));
    press("title bar", 20, 5);
    press("in the requester", 140, 55);
    press("in the window", 300, 60);
    press("beside the window", 500, 150);
    EndRequest(&r, w1);
    Delay(5);
    press("title bar after EndRequest", 20, 5);
    r.Flags = NOISYREQ;
    P_BOOL("Request noisy", Request(&r, w1));
    press("title bar", 20, 5);
    press("in the requester", 140, 55);
    EndRequest(&r, w1);
    Delay(5);

    P_SECTION("WFLG_RMBTRAP");
    Forbid(); w1->Flags |= WFLG_RMBTRAP; Permit();
    press("title bar", 20, 5);
    press("in the window", 200, 60);
    press("beside the window", 500, 150);
    Forbid(); w1->Flags &= ~WFLG_RMBTRAP; Permit();

    P_SECTION("the active window has no menu, another one has");
    w2 = win(110, 0);
    if (w2) {
        press("title bar", 20, 5);
        press("in the active window", 200, 140);
        press("in the other window", 200, 60);
        press("beside both", 500, 180);
        CloseWindow(w2);
        w2 = NULL;
    }
    ClearMenuStrip(w1);
    CloseWindow(w1);
    CloseScreen(s);
    CloseDevice((struct IORequest *)in);
    probe_flush();
    return 0;
}
