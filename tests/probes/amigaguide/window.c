/*
 * Probe (Phase 254): the guide window of amigaguide.library - ports, keys,
 * menus, gadgets, and what the program hears about them.
 * rdd: time 200
 */
#define AG_INPUT
#include "ag.h"

static APTR h;

static void k(const char *n, int code, int qual) { key(code, qual); Delay(25); state(n); msgs(h, " ", 2); }
static void cmd(const char *c) { SendAmigaGuideCmdA(h, (STRPTR)c, NULL); Delay(50); state(c); msgs(h, " ", 2); }

static void ports(void)
{
    struct Node *p;
    Forbid(); probe_s("ports:"); for (p = SysBase->PortList.lh_Head; p->ln_Succ; p = p->ln_Succ) if (p->ln_Name && (p->ln_Name[0] == 'A' || p->ln_Name[0] == 'a')) { probe_ch(' '); probe_s(p->ln_Name); } Permit(); probe_ch('\n');
}

int main(void)
{
    struct NewAmigaGuide n = { 0 };
    struct Window *w;
    int i;

    begin(); input_open();
    n.nag_Name = (STRPTR)"RAM:t.guide"; n.nag_BaseName = (STRPTR)"AGTest"; n.nag_ClientPort = (STRPTR)"AGTEST"; n.nag_Node = (STRPTR)"long"; n.nag_Line = 3;
    h = OpenAmigaGuideAsyncA(&n, NULL);
    msgs(h, "opened", 60); state("opened");
    SendAmigaGuideContextA(h, NULL); msgs(h, "context without a table", 100); state("window");
    cmd("LINK nowhere"); cmd("LINK two");
    ports();
    w = guide_window();
    if (w) { probe_s("screen title \""); probe_s((char *)w->ScreenTitle); probe_s("\" task "); probe_s(w->UserPort ? ((struct Node *)w->UserPort->mp_SigTask)->ln_Name : "-"); probe_ch('\n'); P_LONG("priority", w->UserPort ? ((struct Node *)w->UserPort->mp_SigTask)->ln_Pri : 99); }
    P_SECTION("keys");
    cmd("LINK long"); k("down", 0x4d, 0); k("down", 0x4d, 0); k("shift down", 0x4d, 1); k("up", 0x4c, 0); k("shift up", 0x4c, 1); k("alt down", 0x4d, 0x10); k("alt up", 0x4c, 0x10); k("ctrl down", 0x4d, 8); k("ctrl up", 0x4c, 8);
    k("right", 0x4e, 0); k("left", 0x4f, 0); k("shift right", 0x4e, 1);
    k("space", 0x40, 0); k("backspace", 0x41, 0); k("keypad 2", 0x1e, 0); k("keypad 9", 0x3f, 0); k("keypad 3", 0x1f, 0); k("keypad 7", 0x3d, 0);
    cmd("LINK main"); k("tab", 0x42, 0); k("return", 0x44, 0);
    for (i = 0; i < 10; i++)
    {
        static const UBYTE c[] = { 0x33, 0x17, 0x25, 0x13, 0x38, 0x39, 0x0b, 0x36, 0x19, 0x35 }; static const char *nm[] = { "c", "i", "h", "r", "comma", "period", "minus", "n", "p", "b" };
        cmd("LINK two"); k(nm[i], c[i], 0); cmd("LINK two"); k("  shifted", c[i], 1);
    }
    k("help", 0x5f, 0);
    P_SECTION("menu keys");
    cmd("LINK two"); k("A-C copy", 0x33, 0x80); k("A-] clear", 0x1b, 0x80);
    P_SECTION("gadgets");
    cmd("LINK long");
    if ((w = guide_window())) { to(w->Width - 8, w->Height - 15); button(1); button(0); Delay(20); { ULONG v = 0; struct Gadget *g; for (g = w->FirstGadget; g->NextGadget; g = g->NextGadget) ; GetAttr(DTA_TopVert, g, &v); probe_s("down arrow: "); probe_s(v > 0 && v < 9 ? "moved\n" : "elsewhere\n"); } cmd("LINK long"); to(w->Width - 8, w->Height - 25); button(1); button(0); Delay(20); state("up arrow");
      to(20, 20); button(1); button(0); Delay(30); state("contents button"); msgs(h, " ", 2); }
    { APTR h1 = h; n.nag_ClientPort = NULL; h = OpenAmigaGuideAsyncA(&n, NULL); Delay(40); ports(); CloseAmigaGuide(h); n.nag_BaseName = NULL; h = OpenAmigaGuideAsyncA(&n, NULL); Delay(40); ports(); CloseAmigaGuide(h); h = h1; }
    k("escape", 0x45, 0); state("after escape"); cmd("LINK two");
    if ((w = guide_window())) { to(8, 5); button(1); button(0); Delay(30); state("close gadget"); msgs(h, " ", 20); }
    cmd("LINK two"); k("A-Q", 0x10, 0x80); cmd("LINK two"); k("q", 0x10, 0);
    cmd("LINK two"); k("ctrl-C", 0x33, 8);
    CloseAmigaGuide(h); Delay(20); state("closed");
    return 0;
}
