/*
 * Probe: SetPrefs() and the Workbench colours.  Programs of the 1.x days
 * recolour the Workbench with GetPrefs() + SetPrefs() (Fish 90 PrtDrvGen,
 * colour tools): which pens change, on which screens, whether the size
 * and the inform flag matter, and who gets IDCMP_NEWPREFS.
 */
#include <intuition/intuition.h>
#include <intuition/preferences.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include <stddef.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct Screen *wb, *cs;
static struct Window *w;
static struct Preferences old, p, q;

static void pens(const char *name, struct Screen *s)
{
    LONG i;
    probe_s("  "); probe_s(name);
    for (i = 0; i < 4; i++) { probe_ch(' '); probe_hex(GetRGB4(s->ViewPort.ColorMap, i), 3); }
    probe_s(" |");
    for (i = 16; i < 20; i++) { probe_ch(' '); probe_hex(GetRGB4(s->ViewPort.ColorMap, i), 3); }
    probe_ch('\n');
}

static void prefs(const char *name, struct Preferences *x)
{
    probe_s("  "); probe_s(name);
    probe_ch(' '); probe_hex(x->color0, 3); probe_ch(' '); probe_hex(x->color1, 3);
    probe_ch(' '); probe_hex(x->color2, 3); probe_ch(' '); probe_hex(x->color3, 3);
    probe_s(" |"); probe_ch(' '); probe_hex(x->color17, 3); probe_ch(' '); probe_hex(x->color18, 3);
    probe_ch(' '); probe_hex(x->color19, 3); probe_ch('\n');
}

static void state(void)
{
    struct IntuiMessage *m;
    LONG n = 0;

    Delay(5);
    pens("workbench", wb);
    pens("custom   ", cs);
    GetPrefs(&q, sizeof(q));
    prefs("GetPrefs ", &q);
    while ((m = (struct IntuiMessage *)GetMsg(w->UserPort))) { if (m->Class == IDCMP_NEWPREFS) n++; ReplyMsg((struct Message *)m); }
    probe_s("  NEWPREFS "); probe_dec(n); probe_ch('\n');
}

static void set(const char *name, UWORD base, LONG size, LONG inform)
{
    struct Preferences *r;

    P_SECTION(name);
    GetPrefs(&p, sizeof(p));
    p.color0 = base; p.color1 = base + 1; p.color2 = base + 2; p.color3 = base + 3;
    p.color17 = base + 0x101; p.color18 = base + 0x102; p.color19 = base + 0x103;
    r = SetPrefs(&p, size, inform);
    probe_s("  returns the argument "); probe_dec(r == &p); probe_ch('\n');
    state();
}

int main(void)
{
    struct NewScreen ns = { 0, 0, 320, 100, 2, 0, 1, 0, CUSTOMSCREEN, NULL, (UBYTE *)"Screen", NULL, NULL };
    struct Screen *late;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    wb = LockPubScreen((STRPTR)"Workbench");
    cs = OpenScreen(&ns);
    w = OpenWindowTags(NULL, WA_PubScreen, (ULONG)wb, WA_Left, 10, WA_Top, 20, WA_Width, 100, WA_Height, 40,
                       WA_IDCMP, IDCMP_NEWPREFS, TAG_END);
    if (!wb || !cs || !w) { probe_s("no screens\n"); return 20; }
    GetPrefs(&old, sizeof(old));

    P_SECTION("start");
    probe_s("  offsets "); probe_dec(offsetof(struct Preferences, color17)); probe_ch(' ');
    probe_dec(offsetof(struct Preferences, color0)); probe_ch(' '); probe_dec(sizeof(struct Preferences)); probe_ch('\n');
    state();

    P_SECTION("unchanged");
    SetPrefs(&old, sizeof(old), TRUE);
    state();

    set("all, inform", 0x450, sizeof(p), TRUE);
    set("all, silent", 0x560, sizeof(p), FALSE);
    set("up to color1, inform", 0x670, offsetof(struct Preferences, color2), TRUE);
    set("without colours, inform", 0x780, offsetof(struct Preferences, color17), TRUE);

    P_SECTION("other pens set by hand, then a change of nothing");
    SetRGB4(&wb->ViewPort, 1, 1, 2, 3);
    SetPrefs(&p, offsetof(struct Preferences, PointerTicks), TRUE);
    state();

    P_SECTION("a screen opened afterwards");
    late = OpenScreen(&ns);
    if (late) { pens("late     ", late); CloseScreen(late); }

    P_SECTION("back");
    SetPrefs(&old, sizeof(old), TRUE);
    state();

    CloseWindow(w);
    CloseScreen(cs);
    UnlockPubScreen(NULL, wb);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
