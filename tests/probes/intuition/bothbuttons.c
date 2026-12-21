/*
 * Probe: both mouse buttons held in a window that has a menu strip and does
 * not trap the right button.  Presses and releases the buttons in several
 * orders through input.device and prints the IDCMP messages each order
 * brings (class, code, button qualifiers).  Sculpt 3D adds a vertex when the
 * right button is pressed while the left one is held.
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
static UWORD g_qual;            /* buttons held, as a mouse would report them */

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
    ie.ie_Qualifier = g_qual;
    ie.ie_EventAddress = (APTR)&pp;
    send(&ie);
}

/* code IECODE_LBUTTON or IECODE_RBUTTON */
static void button(UWORD code, BOOL down)
{
    struct InputEvent ie;
    UWORD bit = (code == IECODE_LBUTTON) ? IEQUALIFIER_LEFTBUTTON : IEQUALIFIER_RBUTTON;

    if (down)
        g_qual |= bit;
    else
        g_qual &= ~bit;
    memset(&ie, 0, sizeof(ie));
    ie.ie_Class = IECLASS_RAWMOUSE;
    ie.ie_Code = down ? code : (code | IECODE_UP_PREFIX);
    ie.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE | g_qual;
    send(&ie);
}

static void drain(const char *what)
{
    struct IntuiMessage *m;

    Delay(10);
    probe_s(what);
    probe_s(":");
    while ((m = (struct IntuiMessage *)GetMsg(g_win->UserPort)))
    {
        if (m->Class == IDCMP_MOUSEBUTTONS)
            probe_s(" button");
        else if (m->Class == IDCMP_MENUPICK)
            probe_s(" menupick");
        else
            ps_kx(" class", m->Class, 8);
        ps_kx("code", m->Code, 4);
        ps_kx("qual", m->Qualifier & (IEQUALIFIER_LEFTBUTTON | IEQUALIFIER_RBUTTON), 4);
        ReplyMsg((struct Message *)m);
    }
    probe_ch('\n');
}

static struct IntuiText g_itext = { 0, 1, JAM1, 2, 1, NULL, (UBYTE *)"Item", NULL };
static struct MenuItem g_item = { NULL, 0, 0, 80, 10, ITEMTEXT | ITEMENABLED | HIGHCOMP,
                                  0, (APTR)&g_itext, NULL, 0, NULL, MENUNULL };
static struct Menu g_menu = { NULL, 0, 0, 60, 10, MENUENABLED, (BYTE *)"Menu", &g_item };

int main(void)
{
    struct NewWindow nw;
    WORD x, y;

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
    nw.IDCMPFlags = IDCMP_MOUSEBUTTONS | IDCMP_MENUPICK;
    nw.Flags = WFLG_ACTIVATE | WFLG_SMART_REFRESH | WFLG_DRAGBAR;
    nw.Title = (UBYTE *)"bothbuttons";
    nw.Screen = g_scr;
    nw.Type = PUBLICSCREEN;
    g_win = OpenWindow(&nw);
    if (!g_win)
    {
        probe_s("OpenWindow failed\n");
        return 20;
    }
    SetMenuStrip(g_win, &g_menu);
    Delay(20);
    x = g_win->LeftEdge + 150;
    y = g_win->TopEdge + 80;

    pointer_to(x, y);
    button(IECODE_RBUTTON, TRUE);
    button(IECODE_RBUTTON, FALSE);
    drain("right alone");

    pointer_to(x, y);
    button(IECODE_LBUTTON, TRUE);
    button(IECODE_RBUTTON, TRUE);
    button(IECODE_RBUTTON, FALSE);
    button(IECODE_LBUTTON, FALSE);
    drain("left, right, right up, left up");

    pointer_to(x, y);
    button(IECODE_LBUTTON, TRUE);
    button(IECODE_RBUTTON, TRUE);
    button(IECODE_LBUTTON, FALSE);
    button(IECODE_RBUTTON, FALSE);
    drain("left, right, left up, right up");

    pointer_to(x, y);
    button(IECODE_LBUTTON, TRUE);
    button(IECODE_RBUTTON, TRUE);
    pointer_to(x + 20, y + 10);
    button(IECODE_RBUTTON, FALSE);
    button(IECODE_LBUTTON, FALSE);
    drain("left, right, move, right up, left up");

    pointer_to(x, y);
    button(IECODE_RBUTTON, TRUE);
    button(IECODE_LBUTTON, TRUE);
    button(IECODE_LBUTTON, FALSE);
    button(IECODE_RBUTTON, FALSE);
    drain("right, left, left up, right up");

    ClearMenuStrip(g_win);
    CloseWindow(g_win);
    UnlockPubScreen(NULL, g_scr);
    CloseDevice((struct IORequest *)g_ireq);
    DeleteIORequest((struct IORequest *)g_ireq);
    DeleteMsgPort(g_iport);
    CloseLibrary(IntuitionBase);
    return 0;
}
