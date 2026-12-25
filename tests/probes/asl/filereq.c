/*
 * Probe: using the file requester - clicks and double clicks, drawers and
 * Parent, keys, menu shortcuts, multi-selection, save mode, patterns,
 * Restore, Delete, and what AslRequest() returns.  Two programs, because one
 * takes too long: this one up to the keys, filereq2 the rest.
 */
#ifndef PART
#define PART 1
#endif
#include "aslprobe.h"

static struct Window *w;

static struct Gadget *gadget(int id)
{
    struct Gadget *g;

    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (!(g->GadgetType & GTYP_SYSGADGET) && g->GadgetID == id)
            return g;
    return NULL;
}

static const char *buffer(int id)
{
    struct Gadget *g = gadget(id);

    return g ? (const char *)((struct StringInfo *)g->SpecialInfo)->Buffer : "-";
}

/* the strings, the active gadget, and the list: pen, background, text */
static void state(const char *what)
{
    struct Gadget *g;
    char o[40];
    int i, pen, bg;

    Delay(15);
    probe_s("* "); str(what);
    if (answer >= 0) {
        probe_s(" => "); num(answer);
        probe_s("file ["); str((char *)fr->fr_File); probe_s("] drawer ["); str((char *)fr->fr_Drawer);
        probe_s("] pattern ["); str((char *)fr->fr_Pattern); probe_s("] args "); num(fr->fr_NumArgs);
        for (i = 0; i < fr->fr_NumArgs; i++) {
            char n[80];

            n[0] = 0;
            NameFromLock(fr->fr_ArgList[i].wa_Lock, n, sizeof(n));
            probe_ch('{'); str(n); probe_ch('|'); str((char *)fr->fr_ArgList[i].wa_Name); probe_ch('}');
        }
        probe_s(" box "); num(fr->fr_LeftEdge); num(fr->fr_TopEdge); num(fr->fr_Width); num(fr->fr_Height);
        probe_ch('\n');
        return;
    }
    probe_s(" P["); str(buffer(8)); probe_s("] D["); str(buffer(9)); probe_s("] F["); str(buffer(10)); probe_s("] active ");
    for (g = w->FirstGadget; g; g = g->NextGadget)
        if ((g->GadgetType & GTYP_GTYPEMASK) == GTYP_STRGADGET && (g->Flags & GFLG_SELECTED))
            num(g->GadgetID);
    probe_ch('\n');
    for (i = 0; i < 11; i++)
        if (readline(w, 12, 15 + 9 * i, 24, o, &pen, &bg)) {
            probe_s("   "); num(pen); num(bg); str(o); probe_ch('\n');
        }
}

static void line(int i, UWORD qual, int times)
{
    click(w->LeftEdge + 40, w->TopEdge + 18 + 9 * i, qual, times);
}

static void press(int id)
{
    struct Gadget *g = gadget(id);

    click(w->LeftEdge + g->LeftEdge + g->Width - 8, w->TopEdge + g->TopEdge + 4, 0, 1);
}

static void ramiga(UWORD code) { key(code, IEQUALIFIER_RCOMMAND); }

static void begin(const char *what, const char *drawer)
{
    P_SECTION(what);
    tag(ASLFR_InitialDrawer, (ULONG)drawer);
    tag(ASLFR_InitialWidth, 400);
    w = open_requester();
    state("open");
}

int main(void)
{
    static const char *a = "RAM:aslt";

    if (!init())
        return 20;
    setup();

#if PART == 1
    begin("a file and OK", a);
    line(1, 0, 1); state("click alpha");
    line(3, 0, 1); state("click Beta.txt");
    press(1); state("OK"); close_requester();
    begin("double click", a);
    line(1, 0, 2); state("double click alpha"); close_requester();

    begin("drawers", a);
    line(8, 0, 1); state("click Drawer1");
    line(1, 0, 1); state("click sub");
    press(5); state("Parent");
    press(5); state("Parent"); close_requester();

    begin("keys", a);
    key(0x4d, 0); state("cursor down");
    key(0x4d, 0); state("cursor down");
    key(0x4c, 0); state("cursor up");
    ramiga(0x36); state("Amiga-N");
    ramiga(0x28); state("Amiga-L");
    key(0x4d, IEQUALIFIER_LSHIFT); state("shift cursor down");
    key(0x4c, IEQUALIFIER_LSHIFT); state("shift cursor up"); close_requester();

    begin("scrolling with the keys", "RAM:aslm");
    { int i; for (i = 0; i < 13; i++) ramiga(0x36); }
    state("13 x Amiga-N");
    key(0x4c, IEQUALIFIER_LSHIFT); state("shift cursor up");
    key(0x4d, IEQUALIFIER_LSHIFT); state("shift cursor down");
    key(0x4d, IEQUALIFIER_LSHIFT); state("shift cursor down"); close_requester();

    tag(ASLFR_InitialFile, (ULONG)"zz");
    begin("from a file to the drawers", a);
    ramiga(0x36); state("Amiga-N at zz"); close_requester();
    tag(ASLFR_InitialFile, (ULONG)"f");
    begin("from a name that is not there", a);
    ramiga(0x36); state("Amiga-N at f"); close_requester();

#else
    tag(ASLFR_InitialFile, (ULONG)"alpha");
    begin("typing before a given name", a);
    key(0x0a, 0); state("0 typed"); close_requester();
    tag(ASLFR_InitialFile, (ULONG)"exec.c");
    begin("Return in File", a);
    key(0x44, 0); state("Return"); close_requester();
    begin("Return in Drawer", a);
    key(0x42, 0); state("Tab");
    ramiga(0x32); state("Amiga-X");
    key(0x13, 0); key(0x20, 0); key(0x37, 0); key(0x29, IEQUALIFIER_LSHIFT);
    { static const UBYTE k[] = { 0x20, 0x21, 0x28, 0x37 }; int i; for (i = 0; i < 4; i++) key(k[i], 0); }
    state("ram:aslm typed");
    key(0x44, 0); state("Return"); close_requester();

    tag(ASLFR_InitialFile, (ULONG)"alpha");
    begin("Restore", a);
    line(8, 0, 1); state("click Drawer1");
    ramiga(0x13); state("Amiga-R"); close_requester();

    tag(ASLFR_DoMultiSelect, TRUE);
    begin("multi-selection", a);
    line(1, 0, 1); line(3, IEQUALIFIER_LSHIFT, 1); line(5, IEQUALIFIER_LSHIFT, 1); state("three files");
    line(1, IEQUALIFIER_LSHIFT, 1); state("shift click alpha again");
    press(1); state("OK"); close_requester();
    tag(ASLFR_DoMultiSelect, TRUE);
    begin("multi-selection, a typed name", a);
    key(0x0a, 0); state("0 typed");
    press(1); state("OK"); close_requester();

    tag(ASLFR_DoSaveMode, TRUE);
    begin("save mode", a);
    line(1, 0, 2); state("double click alpha");
    press(1); state("OK"); close_requester();

    tag(ASLFR_DoPatterns, TRUE);
    begin("pattern", a);
    press(8); ramiga(0x32); key(0x03, IEQUALIFIER_LSHIFT); key(0x3a, IEQUALIFIER_LSHIFT); key(0x39, 0); key(0x33, 0);
    state("#?.c typed");
    key(0x44, 0); state("Return");
    press(1); state("OK"); close_requester();
    tag(ASLFR_InitialPattern, (ULONG)"(z#?|#?.c)"); tag(ASLFR_FilterDrawers, TRUE);
    begin("pattern for drawers too, no gadget", a); close_requester();
    tag(ASLFR_RejectIcons, TRUE);
    begin("no icons", a); close_requester();
    tag(ASLFR_DrawersOnly, TRUE);
    begin("drawers only", a);
    line(0, 0, 1); state("click Drawer1");
    press(1); state("OK"); close_requester();

    begin("moved and sized", a);
    SizeWindow(w, 40, -20); MoveWindow(w, 5, 6); Delay(60);
    press(2); state("Cancel"); close_requester();
    begin("close gadget", a);
    click(w->LeftEdge + 8, w->TopEdge + 5, 0, 1); state("closed"); close_requester();

    tag(ASLFR_InitialFile, (ULONG)"alpha");
    begin("Delete", a);
    ramiga(0x22); Delay(20);
    probe_s("requester ["); str((char *)IntuitionBase->ActiveWindow->Title); probe_s("] ");
    num(IntuitionBase->ActiveWindow->Width); num(IntuitionBase->ActiveWindow->Height); probe_ch('\n');
    key(0x35, IEQUALIFIER_LCOMMAND); state("Left-Amiga-B");
    ramiga(0x22); Delay(20);
    key(0x34, IEQUALIFIER_LCOMMAND); state("Amiga-D, Left-Amiga-V");
    {
        BPTR l = Lock("RAM:aslt/alpha", ACCESS_READ);
        P_BOOL("alpha is still there", l != 0);
        if (l)
            UnLock(l);
    }
    close_requester();

#endif

    CloseDevice((struct IORequest *)in);
    probe_flush();
    return 0;
}
