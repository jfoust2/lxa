/*
 * Probe (Phase 254): gadget help (HelpControl(), IDCMP_GADGETHELP) and menu
 * help (WA_MenuHelp, IDCMP_MENUHELP).
 * rdd: time 120
 */
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <intuition/cghooks.h>
#define AG_INPUT
#include "../amigaguide/ag.h"

static struct Window *a, *b;
static struct Gadget *g1, *g2, *g3, *g4, *plain;
static volatile ULONG answer; static volatile int tests;
static struct IClass *cl;

static ULONG __saveds cust(register struct IClass *c __asm("a0"), register Object *o __asm("a2"), register Msg m __asm("a1"))
{
    if (m->MethodID == GM_HELPTEST) { struct gpHitTest *h = (struct gpHitTest *)m; tests++; (void)h; return answer; }
    if (m->MethodID == GM_HITTEST) return GMR_GADGETHIT;
    if (m->MethodID == GM_RENDER) return 0;
    return DoSuperMethodA(c, o, m);
}

static void show(struct Window *w, const char *name)
{
    struct IntuiMessage *m; static char last[40]; int n = 0;
    last[0] = 0;
    while ((m = (struct IntuiMessage *)GetMsg(w->UserPort)))
    {
        const char *k = NULL; APTR i = m->IAddress; char t[40]; int j = 0, e; ULONG c = m->Code;
        if (m->Class == IDCMP_GADGETHELP) k = !i ? "nothing" : i == (APTR)a ? "window a" : i == (APTR)b ? "window b" : i == (APTR)g1 ? "g1" : i == (APTR)g2 ? "g2" : i == (APTR)g3 ? "g3" : i == (APTR)g4 ? "g4" : i == (APTR)plain ? "plain" : "?";
        if (k && k[0] == '?') { struct Gadget *g = (struct Gadget *)i; int s = g->GadgetType & GTYP_SYSTYPEMASK; k = s == GTYP_CLOSE ? "close" : s == GTYP_WDRAGGING ? "drag" : s == GTYP_WUPFRONT ? "depth" : s == GTYP_SIZING ? "size" : s == GTYP_WDOWNBACK ? "zoom" : s ? "system" : "?"; }
        if (k) { probe_ch(' '); probe_s(name); probe_s(":help "); probe_s(k); if (c) { probe_ch('='); probe_hex(c, 4); } n++; }
        else if (m->Class == IDCMP_MENUHELP) { probe_ch(' '); probe_s(name); probe_s(":menuhelp "); probe_hex(c, 4); }
        else if (m->Class == IDCMP_MENUPICK) { probe_ch(' '); probe_s(name); probe_s(":menupick "); probe_hex(c, 4); }
        else if (m->Class == IDCMP_RAWKEY && !(c & 0x80)) { probe_ch(' '); probe_s(name); probe_s(":key "); probe_hex(c, 4); }
        (void)t; (void)j; (void)e; ReplyMsg((struct Message *)m);
    }
}
static void log2(const char *what) { Delay(15); probe_s(what); probe_ch(':'); show(a, "a"); if (b) show(b, "b"); if (tests) probe_s(" asked"); tests = 0; probe_ch('\n'); }
static void at(struct Window *w, int x, int y, const char *what) { target = w; to(x, y); log2(what); }
static void quiet(struct Window *w, int x, int y) { struct IntuiMessage *m; target = w; to(x, y); Delay(15); while ((m = (struct IntuiMessage *)GetMsg(a->UserPort))) ReplyMsg((struct Message *)m); if (b) while ((m = (struct IntuiMessage *)GetMsg(b->UserPort))) ReplyMsg((struct Message *)m); }
static void rmb(int down)
{
    struct InputEvent ie; clear(&ie); ie.ie_Class = IECLASS_RAWMOUSE; ie.ie_Code = down ? IECODE_RBUTTON : IECODE_RBUTTON | IECODE_UP_PREFIX; ie.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE | (down ? IEQUALIFIER_RBUTTON : 0); send(&ie);
}
static void helpkey(void) { struct InputEvent ie; clear(&ie); ie.ie_Class = IECLASS_RAWKEY; ie.ie_Code = 0x5f; send(&ie); ie.ie_Code = 0xdf; send(&ie); }

static void tour(void)
{
    at(a, 150, 90, "window"); at(a, 152, 90, "window again"); at(a, 30, 30, "g1"); at(a, 32, 31, "g1 again"); at(a, 30, 50, "g2 without"); at(a, 30, 70, "g3 custom"); at(a, 32, 70, "g3 again");
    at(a, 30, 90, "g4 disabled"); at(a, 130, 30, "plain"); at(a, 5, 5, "close"); at(a, 60, 5, "title"); at(a, a->Width - 5, 5, "depth"); at(a, a->Width - 30, 5, "zoom"); at(a, a->Width - 5, a->Height - 4, "size"); at(a, 1, 60, "border"); at(b, 40, 40, "window b"); at(b, 5, 5, "b's close"); at(a, 250, 180, "screen"); at(a, 255, 180, "screen again");
}

static struct TagItem wt[] = { { WA_Left, 20 }, { WA_Top, 20 }, { WA_Width, 240 }, { WA_Height, 110 }, { WA_Flags, WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_SIZEGADGET | WFLG_ACTIVATE }, { WA_IDCMP, IDCMP_GADGETHELP | IDCMP_MENUHELP | IDCMP_MENUPICK | IDCMP_RAWKEY }, { WA_MenuHelp, TRUE }, { WA_HelpGroup, 0 }, { TAG_DONE } };

static struct IntuiText it1 = { 0, 1, JAM1, 0, 1, NULL, (UBYTE *)"Item one", NULL }, it2 = { 0, 1, JAM1, 0, 1, NULL, (UBYTE *)"Item two", NULL };
static struct MenuItem i2 = { NULL, 0, 10, 80, 10, ITEMTEXT | HIGHCOMP, 0, &it2, NULL, 0, NULL, MENUNULL }, i1 = { &i2, 0, 0, 80, 10, ITEMTEXT | ITEMENABLED | HIGHCOMP, 0, &it1, NULL, 0, NULL, MENUNULL };
static struct Menu menu = { NULL, 0, 0, 60, 10, MENUENABLED, (BYTE *)"Menu", &i1 };

int main(void)
{
    begin(); input_open();
    cl = MakeClass(NULL, (STRPTR)"gadgetclass", NULL, 0, 0); cl->cl_Dispatcher.h_Entry = (ULONG (*)())cust;
    a = OpenWindowTagList(NULL, wt); wt[0].ti_Data = 300; wt[4].ti_Data &= ~WFLG_ACTIVATE; b = OpenWindowTagList(NULL, wt);
    if (!a || !b) { probe_s("no window\n"); return 1; }
    g1 = NewObject(NULL, (STRPTR)"strgclass", GA_Left, 20, GA_Top, 25, GA_Width, 60, GA_Height, 12, GA_GadgetHelp, TRUE, TAG_DONE);
    g2 = NewObject(NULL, (STRPTR)"strgclass", GA_Left, 20, GA_Top, 45, GA_Width, 60, GA_Height, 12, TAG_DONE);
    g3 = NewObject(cl, NULL, GA_Left, 20, GA_Top, 65, GA_Width, 60, GA_Height, 12, GA_GadgetHelp, TRUE, TAG_DONE);
    g4 = NewObject(NULL, (STRPTR)"strgclass", GA_Left, 20, GA_Top, 85, GA_Width, 60, GA_Height, 12, GA_GadgetHelp, TRUE, GA_Disabled, TRUE, TAG_DONE);
    plain = NewObject(NULL, (STRPTR)"strgclass", GA_Left, 120, GA_Top, 25, GA_Width, 60, GA_Height, 12, TAG_DONE); plain->Flags &= ~GFLG_EXTENDED;
    AddGadget(a, g1, -1); AddGadget(a, g2, -1); AddGadget(a, g3, -1); AddGadget(a, g4, -1); AddGadget(a, plain, -1); Delay(10);
    answer = 7;
    P_SECTION("help not asked for"); at(a, 30, 30, "g1"); at(a, 150, 90, "window");
    HelpControl(a, HC_GADGETHELP); log2("switched on");
    P_SECTION("help"); tour();
    answer = 0xffffffff; at(a, 30, 70, "g3 answers -1"); answer = 0x12345; at(a, 150, 90, "window"); at(a, 30, 70, "g3 answers 0x12345"); answer = 0; at(a, 150, 90, "window"); at(a, 30, 70, "g3 answers 0");
    at(a, 30, 30, "g1"); button(1); log2("button down"); at(a, 150, 90, "window, button held"); button(0); log2("button up"); helpkey(); log2("help key");
    HelpControl(b, HC_GADGETHELP); P_SECTION("both windows"); at(a, 30, 30, "g1"); at(b, 40, 40, "window b"); at(a, 150, 90, "window");
    HelpControl(b, 0); ActivateWindow(b); log2("b active without help"); at(a, 30, 30, "g1"); HelpControl(a, 0); ActivateWindow(a); log2("off"); at(a, 150, 90, "window"); at(a, 30, 30, "g1");
    P_SECTION("menus"); SetMenuStrip(a, &menu); HelpControl(a, HC_GADGETHELP); ActivateWindow(a); log2("active"); 
    quiet(a, -10, -15); rmb(1); log2("menu"); helpkey(); log2("help key on the title"); rmb(0); log2("menu button up");
    quiet(a, -10, -15); rmb(1); to(0, -5); log2("item one"); helpkey(); log2("help key"); rmb(0); log2("menu button up");
    quiet(a, -10, -15); rmb(1); to(0, 5); log2("item two, disabled"); helpkey(); log2("help key"); rmb(0); log2("menu button up");
    quiet(a, -10, -15); rmb(1); to(150, 90); log2("beside the menu"); helpkey(); log2("help key"); rmb(0); log2("menu button up");
    ClearMenuStrip(a); rmb(1); helpkey(); log2("no menus, help key"); rmb(0); log2("menu button up");
    CloseWindow(b); b = NULL; CloseWindow(a);
    /* windows of different groups */
    P_SECTION("groups"); wt[0].ti_Data = 20; wt[4].ti_Data |= WFLG_ACTIVATE; wt[7].ti_Tag = WA_HelpGroup; wt[7].ti_Data = 5; a = OpenWindowTagList(NULL, wt); wt[0].ti_Data = 300; wt[4].ti_Data &= ~WFLG_ACTIVATE; b = OpenWindowTagList(NULL, wt);
    HelpControl(a, HC_GADGETHELP); quiet(a, 5, 5); at(a, 150, 90, "window"); at(b, 40, 40, "b of the same group"); at(b, 5, 5, "b's close"); CloseWindow(b); wt[7].ti_Data = 6; b = OpenWindowTagList(NULL, wt); quiet(a, 5, 5); at(a, 150, 90, "window"); at(b, 40, 40, "b of another group"); at(b, 5, 5, "b's close");
    CloseWindow(b); wt[7].ti_Tag = WA_HelpGroupWindow; wt[7].ti_Data = (ULONG)a; b = OpenWindowTagList(NULL, wt); quiet(a, 5, 5); at(a, 150, 90, "window"); at(b, 40, 40, "b with a's group"); CloseWindow(b); b = NULL; CloseWindow(a);
    wt[0].ti_Data = 20; wt[4].ti_Data |= WFLG_ACTIVATE; wt[7].ti_Tag = TAG_IGNORE; a = OpenWindowTagList(NULL, wt); wt[0].ti_Data = 300; wt[4].ti_Data &= ~WFLG_ACTIVATE; b = OpenWindowTagList(NULL, wt);
    HelpControl(a, HC_GADGETHELP); quiet(a, 5, 5); at(a, 150, 90, "window"); at(b, 40, 40, "b, both without a group");
    CloseWindow(b); b = NULL; CloseWindow(a);
    return 0;
}
