/*
 * Probe: where Intuition draws a sub-menu box.  The menu is laid out like
 * Sculpt 3D's Project menu: items 88 wide, sub-items placed to the right of
 * their item (LeftEdge 88).  A second item has sub-items starting at
 * LeftEdge 40 (overlapping the item).  With the menu button held on each
 * item, prints the screen pens along a row through the sub-menu (one letter
 * per pen and pixel), then cancels.  The box covers only the sub-items; the
 * menu's items stay visible beside it.
 */
#include <exec/memory.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/alib_protos.h>
#include <string.h>
#include "idump.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct MsgPort *g_iport;
static struct IOStdReq *g_ireq;
static struct Screen *g_scr;

static void send(struct InputEvent *ie)
{
    g_ireq->io_Command = IND_WRITEEVENT;
    g_ireq->io_Data = (APTR)ie;
    g_ireq->io_Length = sizeof(*ie);
    DoIO((struct IORequest *)g_ireq);
    Delay(5);
}

static void pointer_to(WORD x, WORD y, UWORD qual)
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
    ie.ie_Qualifier = qual;
    ie.ie_EventAddress = (APTR)&pp;
    send(&ie);
}

static void rbutton(BOOL down)
{
    struct InputEvent ie;

    memset(&ie, 0, sizeof(ie));
    ie.ie_Class = IECLASS_RAWMOUSE;
    ie.ie_Code = down ? IECODE_RBUTTON : (IECODE_RBUTTON | IECODE_UP_PREFIX);
    ie.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE | (down ? IEQUALIFIER_RBUTTON : 0);
    send(&ie);
}

static void row(const char *what, WORD y)
{
    WORD x;

    probe_s(what);
    probe_s(": ");
    for (x = 0; x < 320; x++)
        probe_ch((char)('a' + ReadPixel(&g_scr->RastPort, x, y)));
    probe_ch('\n');
}

static struct IntuiText t_load = { 0, 1, JAM1, 0, 0, NULL, (UBYTE *)"Load", NULL };
static struct IntuiText t_ovl = { 0, 1, JAM1, 0, 0, NULL, (UBYTE *)"Overlap", NULL };
static struct IntuiText t_a = { 0, 1, JAM1, 0, 0, NULL, (UBYTE *)"Scene", NULL };
static struct IntuiText t_b = { 0, 1, JAM1, 0, 0, NULL, (UBYTE *)"Image", NULL };

#define IF (ITEMTEXT | ITEMENABLED | HIGHCOMP)
static struct MenuItem s1b = { NULL, 88, 9, 88, 9, IF, 0, (APTR)&t_b, NULL, 0, NULL, 0 };
static struct MenuItem s1a = { &s1b, 88, 0, 88, 9, IF, 0, (APTR)&t_a, NULL, 0, NULL, 0 };
static struct MenuItem s2b = { NULL, 40, 9, 88, 9, IF, 0, (APTR)&t_b, NULL, 0, NULL, 0 };
static struct MenuItem s2a = { &s2b, 40, 0, 88, 9, IF, 0, (APTR)&t_a, NULL, 0, NULL, 0 };
static struct MenuItem i2 = { NULL, 0, 9, 88, 9, IF, 0, (APTR)&t_ovl, NULL, 0, &s2a, 0 };
static struct MenuItem i1 = { &i2, 0, 0, 88, 9, IF, 0, (APTR)&t_load, NULL, 0, &s1a, 0 };
static struct Menu g_menu = { NULL, 100, 0, 72, 9, MENUENABLED, (BYTE *)"Project", &i1 };

int main(void)
{
    struct NewWindow nw;
    struct Window *win;
    WORD tx, iy, i;
    static const char *names[] = { "Load", "Overlap" };

    IntuitionBase = OpenLibrary("intuition.library", 36);
    GfxBase = OpenLibrary("graphics.library", 36);
    if (!IntuitionBase || !GfxBase)
        return 20;
    g_iport = CreateMsgPort();
    g_ireq = (struct IOStdReq *)CreateIORequest(g_iport, sizeof(struct IOStdReq));
    if (!g_ireq || OpenDevice("input.device", 0, (struct IORequest *)g_ireq, 0))
        return 20;
    g_scr = LockPubScreen(NULL);

    memset(&nw, 0, sizeof(nw));
    nw.LeftEdge = 0;
    nw.TopEdge = 60;
    nw.Width = 300;
    nw.Height = 100;
    nw.DetailPen = nw.BlockPen = (UBYTE)-1;
    nw.IDCMPFlags = IDCMP_MENUPICK;
    nw.Flags = WFLG_ACTIVATE | WFLG_SMART_REFRESH | WFLG_DRAGBAR;
    nw.Title = (UBYTE *)"subbox";
    nw.Screen = g_scr;
    nw.Type = PUBLICSCREEN;
    win = OpenWindow(&nw);
    if (!win)
        return 20;
    SetMenuStrip(win, &g_menu);
    Delay(20);

    tx = g_menu.LeftEdge + 10;
    ps_kv("bar", g_scr->BarHeight);
    probe_ch('\n');
    for (i = 0; i < 2; i++)
    {
        iy = g_scr->BarHeight + 4 + 9 * i;
        pointer_to(tx, 3, 0);
        rbutton(TRUE);
        pointer_to(tx, iy, IEQUALIFIER_RBUTTON);
        pointer_to(tx + 2, iy, IEQUALIFIER_RBUTTON);
        Delay(20);
        probe_s(names[i]);
        probe_ch('\n');
        row(" sub row 2", iy + 9);
        row(" sub row 3", iy + 18);
        pointer_to(tx, 3, IEQUALIFIER_RBUTTON);
        Delay(5);
        rbutton(FALSE);
        Delay(20);
    }

    ClearMenuStrip(win);
    CloseWindow(win);
    UnlockPubScreen(NULL, g_scr);
    CloseDevice((struct IORequest *)g_ireq);
    DeleteIORequest((struct IORequest *)g_ireq);
    DeleteMsgPort(g_iport);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
