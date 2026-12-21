/*
 * Probe: mouse and keyboard input on the gadgets of a window requester
 * (Request()).  Clicks the requester's boolean gadgets, its string gadget,
 * the window's own gadget and empty places in and beside the requester,
 * and prints the IDCMP messages each step brings and whether the requester
 * is still up.  Input goes through input.device as a mouse and keyboard
 * would send it.  Sculpt 3D asks every question in such a requester.
 */
#include <exec/memory.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/alib_protos.h>
#include <string.h>
#include "idump.h"

struct Library *IntuitionBase;

static struct MsgPort *g_iport;
static struct IOStdReq *g_ireq;
static struct Screen *g_scr;
static struct Window *g_win;

static void send(struct InputEvent *ie)
{
    g_ireq->io_Command = IND_WRITEEVENT;
    g_ireq->io_Data = (APTR)ie;
    g_ireq->io_Length = sizeof(*ie);
    DoIO((struct IORequest *)g_ireq);
    Delay(3);
}

static void pointer_to(WORD x, WORD y)
{
    struct InputEvent ie;
    struct IEPointerPixel pp;

    memset(&ie, 0, sizeof(ie));
    pp.iepp_Screen = g_scr;
    pp.iepp_Position.X = x;
    pp.iepp_Position.Y = y;
    ie.ie_Class = IECLASS_NEWPOINTERPOS;
    ie.ie_SubClass = IESUBCLASS_PIXEL;
    ie.ie_Code = IECODE_NOBUTTON;
    ie.ie_EventAddress = (APTR)&pp;
    send(&ie);
}

static void button(BOOL down)
{
    struct InputEvent ie;

    memset(&ie, 0, sizeof(ie));
    ie.ie_Class = IECLASS_RAWMOUSE;
    ie.ie_Code = down ? IECODE_LBUTTON : (IECODE_LBUTTON | IECODE_UP_PREFIX);
    ie.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE | (down ? IEQUALIFIER_LEFTBUTTON : 0);
    send(&ie);
}

static void key(UWORD code)
{
    struct InputEvent ie;

    memset(&ie, 0, sizeof(ie));
    ie.ie_Class = IECLASS_RAWKEY;
    ie.ie_Code = code;
    send(&ie);
    ie.ie_Code = code | IECODE_UP_PREFIX;
    send(&ie);
}

/* a click at a window-relative position */
static void click(WORD x, WORD y)
{
    pointer_to(g_win->LeftEdge + x, g_win->TopEdge + y);
    button(TRUE);
    button(FALSE);
}

/* print the IDCMP messages that arrived and the requester state */
static void drain(const char *what)
{
    struct IntuiMessage *m;

    Delay(10);
    probe_s(what);
    probe_s(":");
    while ((m = (struct IntuiMessage *)GetMsg(g_win->UserPort)))
    {
        if (m->Class == IDCMP_GADGETDOWN)
        {
            probe_s(" down");
            ps_kv("id", ((struct Gadget *)m->IAddress)->GadgetID);
        }
        else if (m->Class == IDCMP_GADGETUP)
        {
            probe_s(" up");
            ps_kv("id", ((struct Gadget *)m->IAddress)->GadgetID);
        }
        else if (m->Class == IDCMP_MOUSEBUTTONS)
        {
            probe_s(" button");
            ps_kx("code", m->Code, 2);
        }
        else if (m->Class == IDCMP_REQSET)
            probe_s(" reqset");
        else if (m->Class == IDCMP_REQCLEAR)
            probe_s(" reqclear");
        else
            ps_kx(" class", m->Class, 8);
        ReplyMsg((struct Message *)m);
    }
    probe_s(" |");
    ps_kv("reqcount", g_win->ReqCount);
    ps_kv("inrequest", (g_win->Flags & WFLG_INREQUEST) != 0);
    probe_ch('\n');
}

static UBYTE g_buf[16] = "12";
static UBYTE g_undo[16];
static struct StringInfo g_si = { g_buf, g_undo, 0, 16 };

static WORD g_box[] = { 0, 0, 59, 0, 59, 13, 0, 13, 0, 0 };
static struct Border g_border = { 0, 0, 1, 0, JAM1, 5, g_box, NULL };

/* requester gadgets */
static struct Gadget g_str = { NULL, 10, 38, 100, 10, GFLG_GADGHCOMP, GACT_RELVERIFY,
                               GTYP_STRGADGET | GTYP_REQGADGET, NULL, NULL, NULL, 0,
                               (APTR)&g_si, 3, NULL };
static struct Gadget g_end = { &g_str, 100, 10, 60, 14, GFLG_GADGHCOMP,
                               GACT_RELVERIFY | GACT_ENDGADGET,
                               GTYP_BOOLGADGET | GTYP_REQGADGET, (APTR)&g_border, NULL, NULL, 0,
                               NULL, 2, NULL };
static struct Gadget g_ok = { &g_end, 10, 10, 60, 14, GFLG_GADGHCOMP,
                              GACT_RELVERIFY | GACT_IMMEDIATE,
                              GTYP_BOOLGADGET | GTYP_REQGADGET, (APTR)&g_border, NULL, NULL, 0,
                              NULL, 1, NULL };
/* the window's own gadget, beside the requester */
static struct Gadget g_wg = { NULL, 20, 110, 60, 14, GFLG_GADGHCOMP, GACT_RELVERIFY,
                              GTYP_BOOLGADGET, (APTR)&g_border, NULL, NULL, 0, NULL, 9, NULL };

int main(void)
{
    struct NewWindow nw;
    struct Requester req;

    IntuitionBase = OpenLibrary("intuition.library", 36);
    if (!IntuitionBase)
        return 20;
    g_iport = CreateMsgPort();
    g_ireq = (struct IOStdReq *)CreateIORequest(g_iport, sizeof(struct IOStdReq));
    if (!g_ireq || OpenDevice("input.device", 0, (struct IORequest *)g_ireq, 0))
    {
        probe_s("no input.device\n");
        return 20;
    }
    g_scr = LockPubScreen(NULL);

    memset(&nw, 0, sizeof(nw));
    nw.LeftEdge = 60;
    nw.TopEdge = 30;
    nw.Width = 300;
    nw.Height = 140;
    nw.DetailPen = nw.BlockPen = (UBYTE)-1;
    nw.IDCMPFlags = IDCMP_GADGETDOWN | IDCMP_GADGETUP | IDCMP_MOUSEBUTTONS |
                    IDCMP_REQSET | IDCMP_REQCLEAR;
    nw.Flags = WFLG_ACTIVATE | WFLG_SMART_REFRESH | WFLG_DRAGBAR;
    nw.FirstGadget = &g_wg;
    nw.Title = (UBYTE *)"reqgadget";
    nw.Screen = g_scr;
    nw.Type = PUBLICSCREEN;
    g_win = OpenWindow(&nw);
    if (!g_win)
    {
        probe_s("OpenWindow failed\n");
        return 20;
    }
    Delay(20);

    InitRequester(&req);
    req.LeftEdge = 20;
    req.TopEdge = 20;
    req.Width = 200;
    req.Height = 60;
    req.ReqGadget = &g_ok;
    req.BackFill = 0;
    P_BOOL("Request", Request(&req, g_win));
    drain("opened");

    click(20 + 10 + 30, 20 + 10 + 7);
    drain("requester gadget 1");
    click(20 + 10 + 30, 110 + 7);
    drain("window gadget");
    click(250, 100);
    drain("window, beside the requester");
    click(20 + 180, 20 + 50);
    drain("requester, no gadget");
    click(20 + 10 + 50, 20 + 38 + 5);
    key(0x07);              /* 7 */
    key(0x44);              /* Return */
    drain("string gadget, 7 and Return");
    probe_s("buffer=");
    probe_s((char *)g_buf);
    probe_ch('\n');
    click(20 + 100 + 30, 20 + 10 + 7);
    drain("end gadget");
    click(20 + 10 + 30, 110 + 7);
    drain("window gadget after");

    CloseWindow(g_win);
    UnlockPubScreen(NULL, g_scr);
    CloseDevice((struct IORequest *)g_ireq);
    DeleteIORequest((struct IORequest *)g_ireq);
    DeleteMsgPort(g_iport);
    CloseLibrary(IntuitionBase);
    return 0;
}
