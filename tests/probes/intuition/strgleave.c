/*
 * Probe (Phase 254): what ends an active string gadget: the menu button and
 * another window becoming active.
 * rdd: time 60
 */
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#define AG_INPUT
#include "../amigaguide/ag.h"

static struct Window *a, *b;
static struct Gadget *g;
static void log2(const char *what)
{
    struct IntuiMessage *m; int w;
    Delay(15); probe_s(what); probe_s(g->Flags & GFLG_SELECTED ? ": selected" : ": not selected");
    for (w = 0; w < 2; w++) while ((m = (struct IntuiMessage *)GetMsg((w ? b : a)->UserPort))) { probe_s(w ? " b:" : " a:"); probe_hex(m->Class, 8); probe_ch('/'); probe_hex(m->Code, 4); ReplyMsg((struct Message *)m); }
    probe_ch('\n');
}
static void rmb(int down)
{
    struct InputEvent ie; clear(&ie); ie.ie_Class = IECLASS_RAWMOUSE; ie.ie_Code = down ? IECODE_RBUTTON : IECODE_RBUTTON | IECODE_UP_PREFIX; ie.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE | (down ? IEQUALIFIER_RBUTTON : 0); send(&ie);
}
static struct TagItem wt[] = { { WA_Left, 20 }, { WA_Top, 20 }, { WA_Width, 240 }, { WA_Height, 110 }, { WA_Flags, WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_ACTIVATE }, { WA_IDCMP, IDCMP_MENUPICK | IDCMP_RAWKEY | IDCMP_GADGETUP | IDCMP_GADGETDOWN | IDCMP_ACTIVEWINDOW | IDCMP_INACTIVEWINDOW }, { TAG_DONE } };
static struct IntuiText it1 = { 0, 1, JAM1, 0, 1, NULL, (UBYTE *)"Item one", NULL };
static struct MenuItem i1 = { NULL, 0, 0, 80, 10, ITEMTEXT | ITEMENABLED | HIGHCOMP, 0, &it1, NULL, 0, NULL, MENUNULL };
static struct Menu menu = { NULL, 0, 0, 60, 10, MENUENABLED, (BYTE *)"Menu", &i1 };
static UBYTE buf[20] = "text", undo[20];
static struct StringInfo si = { buf, undo, 0, 20 };
static struct Gadget old = { NULL, 20, 45, 60, 12, GFLG_GADGHCOMP, GACT_IMMEDIATE | GACT_RELVERIFY, GTYP_STRGADGET, NULL, NULL, NULL, 0, &si, 9 };

static void in(void) { target = a; to(30, g == &old ? 50 : 30); button(1); button(0); log2("clicked"); }

static void one(const char *what, struct Gadget *gad)
{
    g = gad; P_SECTION(what);
    in(); target = a; to(-10, -15); rmb(1); log2("menu button"); to(0, -5); rmb(0); log2("up on the item"); key(0x20, 0); log2("key a");
    in(); target = a; to(150, 90); rmb(1); log2("menu button in the window"); rmb(0); log2("up"); key(0x20, 0); log2("key a");
    in(); ActivateWindow(b); log2("ActivateWindow(b)"); key(0x20, 0); log2("key a"); ActivateWindow(a); log2("ActivateWindow(a)"); key(0x20, 0); log2("key a");
    in(); target = b; to(40, 60); button(1); button(0); log2("click in b"); key(0x20, 0); log2("key a"); ActivateWindow(a); log2("ActivateWindow(a)");
}

int main(void)
{
    begin(); input_open();
    a = OpenWindowTagList(NULL, wt); wt[0].ti_Data = 300; wt[4].ti_Data &= ~WFLG_ACTIVATE; b = OpenWindowTagList(NULL, wt);
    if (!a || !b) { probe_s("no window\n"); return 1; }
    g = NewObject(NULL, (STRPTR)"strgclass", GA_Left, 20, GA_Top, 25, GA_Width, 60, GA_Height, 12, GA_Immediate, TRUE, GA_RelVerify, TRUE, TAG_DONE);
    AddGadget(a, g, -1); AddGadget(a, &old, -1); SetMenuStrip(a, &menu); log2("start");
    one("strgclass", g); one("old", &old);
    ClearMenuStrip(a); CloseWindow(b); CloseWindow(a);
    return 0;
}
