/*
 * Probe: a gadget whose image is as large as the window, and the window's
 * borders: which one is on top?  Fish 514 GearCalc has its background
 * picture in such a gadget; on 3.1 the border lines are over it.  Prints
 * the pens along one row and one column (run lengths) after the window
 * opens, with and without WFLG_ACTIVATE, after it changes its active state
 * and after RefreshWindowFrame() and RefreshGadgets().
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

#define W 200
#define H 60
static struct Image img = { 0, 0, W, H, 0, NULL, 0, 2, NULL };      /* all pen 2 */
static struct Gadget bg = { NULL, 0, 0, 17, 17, GFLG_GADGHCOMP | GFLG_GADGIMAGE, GACT_RELVERIFY,
                            GTYP_BOOLGADGET, (APTR)&img, NULL, NULL, 0, NULL, 1, NULL };

static void runs(struct RastPort *rp, WORD fixed, WORD len, BOOL row)
{
    WORD i, start = 0;
    LONG last = -1, p;

    for (i = 0; i <= len; i++) {
        p = i < len ? (row ? ReadPixel(rp, i, fixed) : ReadPixel(rp, fixed, i)) : -2;
        if (p != last) {
            if (last >= 0) { probe_dec(last); probe_ch('x'); probe_dec(i - start); probe_ch(' '); }
            start = i; last = p;
        }
    }
}

static void look(struct Window *w, const char *what)
{
    probe_s(what); probe_s(": row 30: "); runs(w->RPort, 30, W, TRUE);
    probe_s("| row 5: "); runs(w->RPort, 5, W, TRUE);
    probe_s("| column 100: "); runs(w->RPort, 100, H, FALSE);
    probe_ch('\n');
}

/* the border's rows and columns in full */
static void borders(struct Window *w)
{
    static const WORD ry[] = { 0, 1, 9, 10, 11, 50, 57, 58, 59 }, cx[] = { 0, 1, 2, 3, 180, 181, 182, 198, 199 };
    WORD i;

    for (i = 0; i < 9; i++) { probe_s("  row "); probe_dec(ry[i]); probe_s(": "); runs(w->RPort, ry[i], W, TRUE); probe_ch('\n'); }
    for (i = 0; i < 9; i++) { probe_s("  column "); probe_dec(cx[i]); probe_s(": "); runs(w->RPort, cx[i], H, FALSE); probe_ch('\n'); }
}

/* what SetWindowTitles() repaints: the window is all pen 2 before it */
static void titles(const char *name, struct Screen *s, ULONG flags)
{
    static const char *seq[] = { "A long window title", "Short", "A longer title", NULL, "x", "y" };
    struct Window *w = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Left, 0, WA_Top, 80, WA_Width, W, WA_Height, H,
                                      WA_Flags, flags, WA_Title, (ULONG)"First", TAG_END);
    WORD i;

    P_SECTION(name);
    if (!w)
        return;
    Delay(10);
    for (i = 0; i < 6; i++) {
        SetAPen(w->RPort, 2);
        RectFill(w->RPort, 0, 0, W - 1, H - 1);
        SetWindowTitles(w, (UBYTE *)seq[i], (UBYTE *)-1);
        probe_s(seq[i] ? seq[i] : "NULL"); probe_s(": row 0: "); runs(w->RPort, 0, W, TRUE);
        probe_s("| row 1: "); runs(w->RPort, 1, W, TRUE);
        probe_s("| row 5: "); runs(w->RPort, 5, W, TRUE);
        probe_s("| row 9: "); runs(w->RPort, 9, W, TRUE);
        probe_s("| row 10: "); runs(w->RPort, 10, W, TRUE);
        probe_ch('\n');
    }
    CloseWindow(w);
}

static void run(const char *name, struct Screen *s, ULONG flags, UWORD act)
{
    struct NewWindow nw = { 0, 12, W, H, 0, 1, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
    struct Window *w, *o;

    P_SECTION(name);
    nw.Screen = s;
    nw.Flags = flags;
    nw.FirstGadget = &bg;
    bg.NextGadget = NULL;
    bg.Activation = act;
    nw.TopEdge = 80;
    o = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Left, 210, WA_Top, 12, WA_Width, 60, WA_Height, 40,
                       WA_Activate, TRUE, TAG_END);
    Delay(10);
    w = OpenWindow(&nw);
    if (!w || !o)
        return;
    look(w, "OpenWindow returned");
    Delay(10);
    look(w, "10 ticks later");
    borders(w);
    ActivateWindow(o); Delay(10);
    look(w, "other window active");
    ActivateWindow(w); Delay(10);
    look(w, "this window active");
    RefreshGadgets(w->FirstGadget, w, NULL);
    look(w, "RefreshGadgets");
    RefreshWindowFrame(w);
    look(w, "RefreshWindowFrame");
    RefreshGadgets(&bg, w, NULL);
    SetWindowTitles(w, (UBYTE *)"New", (UBYTE *)-1);
    look(w, "SetWindowTitles");
    CloseWindow(w);
    CloseWindow(o);
}

int main(void)
{
    static UWORD pens[] = { (UWORD)~0 };
    struct Screen *s;
    WORD k;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    for (k = 0; k < 2; k++) {
        s = OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200, SA_Depth, 2, SA_DisplayID, 0x8000,
                           k ? SA_Pens : TAG_IGNORE, (ULONG)pens, SA_Title, (ULONG)"s", TAG_END);
        if (!s)
            return 20;
        probe_s(k ? "== new look\n" : "== old look\n");
        run("all system gadgets, ACTIVATE", s, WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET | WFLG_ACTIVATE, GACT_RELVERIFY);
        run("all system gadgets", s, WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET, GACT_RELVERIFY);
        run("no title bar, ACTIVATE", s, WFLG_ACTIVATE, GACT_RELVERIFY);
        run("gadget marked GACT_TOPBORDER, ACTIVATE", s, WFLG_DRAGBAR | WFLG_ACTIVATE, GACT_RELVERIFY | GACT_TOPBORDER);
        titles("SetWindowTitles, all system gadgets, active", s, WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET | WFLG_ACTIVATE);
        titles("SetWindowTitles, drag bar only, inactive", s, WFLG_DRAGBAR);
        titles("SetWindowTitles, borderless", s, WFLG_BORDERLESS | WFLG_ACTIVATE);
        CloseScreen(s);
    }
    probe_flush();
    return 0;
}
