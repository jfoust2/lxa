/*
 * Probe: when does a window opened with WFLG_ACTIVATE become active - inside
 * OpenWindow() or later (HandShake 2.20, Fish 449, waits for its
 * IDCMP_ACTIVEWINDOW; NoVirus, Fish 180, draws into its title bar right
 * after OpenWindow())?  The same for ActivateWindow(), CloseWindow() and a
 * window without WFLG_ACTIVATE.
 */
#include <exec/ports.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase;
struct Library *GfxBase;
static struct Window *a, *b;

static void state(const char *when)
{
    struct Window *w = IntuitionBase->ActiveWindow;
    probe_s("  "); probe_s(when); probe_s(": active ");
    probe_s(!w ? "none" : w == a ? "a" : w == b ? "b" : "other");
    if (a) { probe_s(" a.flag "); probe_dec((a->Flags & WFLG_WINDOWACTIVE) != 0); }
    if (b) { probe_s(" b.flag "); probe_dec((b->Flags & WFLG_WINDOWACTIVE) != 0); }
    probe_ch('\n');
}
static void msgs(struct Window *w, const char *n)
{
    struct IntuiMessage *m;
    probe_s("  messages "); probe_s(n); probe_ch(':');
    while (w->UserPort && (m = (struct IntuiMessage *)GetMsg(w->UserPort))) {
        probe_ch(' ');
        if (m->Class == IDCMP_ACTIVEWINDOW) probe_s("ACTIVE"); else if (m->Class == IDCMP_INACTIVEWINDOW) probe_s("INACTIVE");
        else if (m->Class == IDCMP_REFRESHWINDOW) probe_s("REFRESH"); else probe_hex(m->Class, 8);
        ReplyMsg((struct Message *)m);
    }
    probe_ch('\n');
}
static struct Window *op(WORD x, ULONG flags, ULONG idcmp, struct Screen *s)
{
    struct NewWindow nw = { 0, 20, 120, 50, -1, -1, 0, 0, NULL, NULL, (UBYTE *)"W", NULL, NULL, 0, 0, 0, 0, WBENCHSCREEN };
    nw.LeftEdge = x; nw.Flags = flags; nw.IDCMPFlags = idcmp;
    if (s) { nw.Screen = s; nw.Type = CUSTOMSCREEN; }
    return OpenWindow(&nw);
}
#define AI (IDCMP_ACTIVEWINDOW | IDCMP_INACTIVEWINDOW)

int main(void)
{
    struct NewScreen ns = { 0, 0, 640, 200, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL, (UBYTE *)"S", NULL, NULL };
    struct Screen *s;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);

    P_SECTION("first window, ACTIVATE");
    a = op(10, WFLG_ACTIVATE, AI, NULL);
    state("after OpenWindow"); msgs(a, "a"); Delay(5); state("later"); msgs(a, "a");
    P_SECTION("second window, ACTIVATE");
    b = op(150, WFLG_ACTIVATE, AI, NULL);
    state("after OpenWindow"); msgs(a, "a"); msgs(b, "b"); Delay(5); state("later"); msgs(a, "a"); msgs(b, "b");
    P_SECTION("ActivateWindow(a)");
    ActivateWindow(a);
    state("after"); Delay(5); state("later"); msgs(a, "a"); msgs(b, "b");
    P_SECTION("ActivateWindow(b), then CloseWindow(b)");
    ActivateWindow(b); CloseWindow(b); b = NULL;
    state("after"); Delay(5); state("later"); msgs(a, "a");
    P_SECTION("window without ACTIVATE");
    b = op(150, 0, AI, NULL);
    state("after OpenWindow"); Delay(5); state("later"); msgs(b, "b"); CloseWindow(b); b = NULL;
    P_SECTION("IDCMP set after OpenWindow");
    b = op(150, WFLG_ACTIVATE, 0, NULL); ModifyIDCMP(b, AI);
    Delay(5); state("later"); msgs(b, "b"); CloseWindow(b); b = NULL;
    Delay(5); state("closed"); CloseWindow(a); a = NULL;
    P_SECTION("ACTIVATE inside Forbid()");
    Forbid(); a = op(10, WFLG_ACTIVATE, AI, NULL); state("after OpenWindow"); Permit(); state("after Permit"); Delay(5); state("later"); msgs(a, "a");
    CloseWindow(a); a = NULL;
    P_SECTION("on a new custom screen, backdrop and borderless");
    s = OpenScreen(&ns);
    a = op(0, WFLG_ACTIVATE | WFLG_BACKDROP | WFLG_BORDERLESS, AI, s);
    state("after OpenWindow"); Delay(5); state("later"); msgs(a, "a");
    b = op(100, WFLG_ACTIVATE, AI, NULL);
    state("a window on the screen behind"); Delay(5); state("later"); msgs(a, "a"); msgs(b, "b");
    CloseWindow(b); CloseWindow(a); CloseScreen(s);
    CloseLibrary(GfxBase); CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
