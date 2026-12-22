/*
 * Probe: the IntuiMessage codes of a GadTools LISTVIEW_KIND clicked with
 * the mouse (sent through input.device as a mouse would).  Prints the
 * class and code of every message GT_GetIMsg() hands out for
 *  - a click on an item,
 *  - a press on one item and a release on another,
 *  - a click whose selection the program resets with GTLV_Selected ~0
 *    while the button is down.
 * AmigaOS 3.1 hands out no GADGETDOWN for a list, only the GADGETUP with
 * the item under the pointer.  LightRAVE 3.1 frees and recreates its
 * gadgets on every GADGETDOWN; lxa passed the list's on, and the
 * GADGETUP that followed reported no item.  (Freeing the gadgets while
 * the button is down hangs 3.1, so the probe does not do that.)
 * The list shows the selection in a string gadget (GTLV_ShowSelected),
 * whose contents are printed too.
 */
#include <exec/memory.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <libraries/gadtools.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/gadtools_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <string.h>
#include "idump.h"

struct Library *IntuitionBase;
struct Library *GadToolsBase;

static struct MsgPort *g_iport;
static struct IOStdReq *g_ireq;
static struct Screen *g_scr;
static struct Window *g_win;
static APTR g_vi;
static struct Gadget *g_glist, *g_lv, *g_str;
static struct Node g_nodes[6];
static struct List g_list;
static const char *g_names[6] = { "None", "Amiga", "DCTV", "EGS", "Firecracker", "IV24" };
static struct TextAttr g_ta = { (STRPTR)"topaz.font", 8, 0, 0 };

#define LV_LEFT 20
#define LV_TOP 30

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

static BOOL make_gadgets(void)
{
    struct NewGadget ng;
    struct Gadget *g;

    g_glist = NULL;
    g = CreateContext(&g_glist);
    memset(&ng, 0, sizeof(ng));
    ng.ng_TextAttr = &g_ta;
    ng.ng_VisualInfo = g_vi;
    ng.ng_LeftEdge = LV_LEFT;
    ng.ng_Width = 160;
    ng.ng_Height = 14;
    ng.ng_GadgetID = 2;
    g_str = g = CreateGadget(STRING_KIND, g, &ng, GTST_MaxChars, 20, TAG_END);
    ng.ng_TopEdge = LV_TOP;
    ng.ng_Height = 64;
    ng.ng_GadgetID = 1;
    g_lv = g = CreateGadget(LISTVIEW_KIND, g, &ng, GTLV_Labels, (ULONG)&g_list,
                            GTLV_ShowSelected, (ULONG)g_str, TAG_END);
    return g != NULL;
}

/* the screen position of item i: one 8 pixel line each, below a 2 pixel
 * frame (probe gadtools/lvspacing) */
static WORD item_x(void) { return g_win->LeftEdge + LV_LEFT + 30; }
static WORD item_y(int i) { return g_win->TopEdge + LV_TOP + 2 + 8 * i + 4; }

static void show(struct IntuiMessage *m)
{
    if (m->Class == IDCMP_GADGETDOWN)
        probe_s(" down");
    else if (m->Class == IDCMP_GADGETUP)
        probe_s(" up");
    else
        return;
    probe_s(":id=");
    probe_dec(((struct Gadget *)m->IAddress)->GadgetID);
    probe_s(",code=");
    probe_dec(m->Code);
}

/* print the messages that are queued; then `reset` resets the list's
 * selection */
static void drain(BOOL reset)
{
    struct IntuiMessage *m;

    Delay(10);
    while ((m = GT_GetIMsg(g_win->UserPort)))
    {
        show(m);
        GT_ReplyIMsg(m);
    }
    if (reset)
        GT_SetGadgetAttrs(g_lv, g_win, NULL, GTLV_Selected, ~0UL, TAG_END);
}

static void selection(void)
{
    probe_s("\n  shown \"");
    probe_s((char *)((struct StringInfo *)g_str->SpecialInfo)->Buffer);
    probe_s("\"\n");
}

/* press on item a, release on item b */
static void pick(const char *name, int a, int b, BOOL reset)
{
    P_SECTION(name);
    probe_s(" ");
    pointer_to(item_x(), item_y(a));
    button(TRUE);
    drain(reset);
    if (b != a)
        pointer_to(item_x(), item_y(b));
    button(FALSE);
    drain(FALSE);
    selection();
}

int main(void)
{
    int i;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GadToolsBase = OpenLibrary((STRPTR)"gadtools.library", 37);
    if (!IntuitionBase || !GadToolsBase)
        return 20;
    g_iport = CreateMsgPort();
    g_ireq = (struct IOStdReq *)CreateIORequest(g_iport, sizeof(struct IOStdReq));
    if (!g_ireq || OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)g_ireq, 0))
        return 20;
    g_scr = LockPubScreen(NULL);
    if (!g_scr)
        return 20;
    g_vi = GetVisualInfo(g_scr, TAG_END);
    NewList(&g_list);
    for (i = 0; i < 6; i++)
    {
        g_nodes[i].ln_Name = (char *)g_names[i];
        AddTail(&g_list, &g_nodes[i]);
    }
    if (!g_vi || !make_gadgets())
        return 20;
    g_win = OpenWindowTags(NULL, WA_Left, 40, WA_Top, 30, WA_Width, 220, WA_Height, 120,
                           WA_Title, (ULONG)"lvclick", WA_Gadgets, (ULONG)g_glist,
                           WA_IDCMP, IDCMP_GADGETDOWN | IDCMP_GADGETUP | LISTVIEWIDCMP,
                           WA_Activate, TRUE, WA_RMBTrap, TRUE, TAG_END);
    if (!g_win)
        return 20;
    GT_RefreshWindow(g_win, NULL);
    Delay(25);
    drain(FALSE);

    pick("click Amiga", 1, 1, FALSE);
    pick("press DCTV, release Firecracker", 2, 4, FALSE);
    pick("click EGS, selection reset while the button is down", 3, 3, TRUE);
    pick("click DCTV", 2, 2, FALSE);

    pointer_to(0, 0);
    CloseWindow(g_win);
    FreeGadgets(g_glist);
    FreeVisualInfo(g_vi);
    UnlockPubScreen(NULL, g_scr);
    CloseDevice((struct IORequest *)g_ireq);
    DeleteIORequest((struct IORequest *)g_ireq);
    DeleteMsgPort(g_iport);
    CloseLibrary(GadToolsBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
