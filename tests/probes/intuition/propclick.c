/*
 * Probe: mouse input on plain Intuition proportional gadgets (not
 * GadTools, not BOOPSI).  Clicks beside the knob page the knob towards the
 * pointer, a knob drag moves it along each free axis; the Pot values after
 * each step and the IDCMP messages seen are printed.  Input goes through
 * input.device as a mouse would send it.  InterChange Plus scrolls its file
 * lists with such gadgets.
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

/* print the IDCMP messages that arrived (class and gadget id) */
static void drain(void)
{
    struct IntuiMessage *m;
    int n = 0;

    Delay(10);
    probe_s("  idcmp:");
    while ((m = (struct IntuiMessage *)GetMsg(g_win->UserPort)))
    {
        if (m->Class == IDCMP_GADGETDOWN)
            probe_s(" down");
        else if (m->Class == IDCMP_GADGETUP)
            probe_s(" up");
        else if (m->Class == IDCMP_MOUSEMOVE)
            n++;
        ReplyMsg((struct Message *)m);
    }
    if (n)
        probe_s(" moves");
    probe_ch('\n');
}

static void pots(struct Gadget *g, const char *what)
{
    struct PropInfo *pi = (struct PropInfo *)g->SpecialInfo;

    probe_s(what);
    ps_kx("hpot", pi->HorizPot, 4);
    ps_kx("vpot", pi->VertPot, 4);
    ps_kv("knobhit", (pi->Flags & KNOBHIT) != 0);
    probe_ch('\n');
}

/* the knob's box in screen coordinates, as the PropInfo describes it */
static void knob(struct Gadget *g, WORD *x0, WORD *y0, WORD *x1, WORD *y1)
{
    struct PropInfo *pi = (struct PropInfo *)g->SpecialInfo;
    WORD rw = pi->CWidth - 2 * pi->LeftBorder, rh = pi->CHeight - 2 * pi->TopBorder;
    WORD kw = rw, kh = rh, kx, ky;

    if (pi->Flags & FREEHORIZ)
    {
        kw = (WORD)(((ULONG)rw * pi->HorizBody) / MAXBODY + 1);
        if (kw < KNOBHMIN) kw = KNOBHMIN;
        if (kw > rw) kw = rw;
    }
    if (pi->Flags & FREEVERT)
    {
        kh = (WORD)(((ULONG)rh * pi->VertBody) / MAXBODY + 1);
        if (kh < KNOBVMIN) kh = KNOBVMIN;
        if (kh > rh) kh = rh;
    }
    kx = (WORD)(((ULONG)(rw - kw) * pi->HorizPot) / MAXPOT);
    ky = (WORD)(((ULONG)(rh - kh) * pi->VertPot) / MAXPOT);
    *x0 = g_win->LeftEdge + g->LeftEdge + pi->LeftBorder + kx;
    *y0 = g_win->TopEdge + g->TopEdge + pi->TopBorder + ky;
    *x1 = *x0 + kw - 1;
    *y1 = *y0 + kh - 1;
}

static void click(WORD x, WORD y)
{
    pointer_to(x, y);
    button(TRUE);
    button(FALSE);
}

static void exercise(struct Gadget *g, const char *name)
{
    struct PropInfo *pi = (struct PropInfo *)g->SpecialInfo;
    BOOL vert = (pi->Flags & FREEVERT) != 0;
    WORD x0, y0, x1, y1, gx, gy, gr, gb;

    P_SECTION(name);
    gx = g_win->LeftEdge + g->LeftEdge;
    gy = g_win->TopEdge + g->TopEdge;
    gr = gx + g->Width - 1;
    gb = gy + g->Height - 1;
    pots(g, "start");
    drain();

    /* two pages forward: beside the knob, near the far end */
    knob(g, &x0, &y0, &x1, &y1);
    click(vert ? (x0 + x1) / 2 : gr - 3, vert ? gb - 3 : (y0 + y1) / 2);
    pots(g, "page fwd");
    drain();
    knob(g, &x0, &y0, &x1, &y1);
    click(vert ? (x0 + x1) / 2 : gr - 3, vert ? gb - 3 : (y0 + y1) / 2);
    pots(g, "page fwd");
    drain();

    /* one page back: beside the knob, near the start */
    knob(g, &x0, &y0, &x1, &y1);
    click(vert ? (x0 + x1) / 2 : gx + 5, vert ? gy + 3 : (y0 + y1) / 2);
    pots(g, "page back");
    drain();

    /* drag the knob 12 pixels forward from its middle */
    knob(g, &x0, &y0, &x1, &y1);
    pointer_to((x0 + x1) / 2, (y0 + y1) / 2);
    button(TRUE);
    pots(g, "held");
    pointer_to((x0 + x1) / 2 + (vert ? 0 : 12), (y0 + y1) / 2 + (vert ? 12 : 0));
    pots(g, "dragged");
    button(FALSE);
    pots(g, "released");
    drain();

    /* drag past the end */
    knob(g, &x0, &y0, &x1, &y1);
    pointer_to((x0 + x1) / 2, (y0 + y1) / 2);
    button(TRUE);
    pointer_to(vert ? (x0 + x1) / 2 : gr + 40, vert ? gb + 40 : (y0 + y1) / 2);
    button(FALSE);
    pots(g, "past end");
    drain();
}

static struct Image k1, k2, k3;
static struct PropInfo p1 = { AUTOKNOB | FREEVERT, 0, 0, 0, (MAXBODY * 6) / 22 };
static struct PropInfo p2 = { AUTOKNOB | FREEVERT | PROPNEWLOOK, 0, 0, 0, (MAXBODY * 6) / 22 };
static struct PropInfo p3 = { AUTOKNOB | FREEHORIZ, 0, 0, (MAXBODY * 1) / 4, 0 };
static struct Gadget g3 = { NULL, 200, 20, 160, 12, GFLG_GADGHNONE, GACT_RELVERIFY | GACT_IMMEDIATE,
                            GTYP_PROPGADGET, (APTR)&k3, NULL, NULL, 0, (APTR)&p3, 3, NULL };
static struct Gadget g2 = { &g3, 100, 20, 18, 100, GFLG_GADGHNONE, GACT_RELVERIFY | GACT_IMMEDIATE,
                            GTYP_PROPGADGET, (APTR)&k2, NULL, NULL, 0, (APTR)&p2, 2, NULL };
static struct Gadget g1 = { &g2, 30, 20, 18, 100, GFLG_GADGHNONE, GACT_RELVERIFY | GACT_IMMEDIATE,
                            GTYP_PROPGADGET, (APTR)&k1, NULL, NULL, 0, (APTR)&p1, 1, NULL };

int main(void)
{
    struct NewWindow nw;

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
    nw.Width = 400;
    nw.Height = 140;
    nw.DetailPen = nw.BlockPen = (UBYTE)-1;
    nw.IDCMPFlags = IDCMP_GADGETDOWN | IDCMP_GADGETUP | IDCMP_MOUSEMOVE;
    nw.Flags = WFLG_ACTIVATE | WFLG_SMART_REFRESH | WFLG_DRAGBAR;
    nw.FirstGadget = &g1;
    nw.Title = (UBYTE *)"propclick";
    nw.Screen = g_scr;
    nw.Type = PUBLICSCREEN;
    g_win = OpenWindow(&nw);
    if (!g_win)
    {
        probe_s("OpenWindow failed\n");
        return 20;
    }
    Delay(20);

    exercise(&g1, "vertical");
    exercise(&g2, "vertical newlook");
    exercise(&g3, "horizontal");

    CloseWindow(g_win);
    UnlockPubScreen(NULL, g_scr);
    CloseDevice((struct IORequest *)g_ireq);
    DeleteIORequest((struct IORequest *)g_ireq);
    DeleteMsgPort(g_iport);
    CloseLibrary(IntuitionBase);
    return 0;
}
