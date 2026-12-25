/*
 * Probe: which window becomes active when the active one is closed, after
 * other windows were activated with ActivateWindow() in several orders
 * (the predecessor at opening time is in intuition/activation).  A window
 * on a second screen is active before each run.
 */
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase;
static struct Window *w[4];
static struct Screen *scr, *scr2;
static struct Window *anchor;

static void show(const char *what)
{
    struct Window *a;
    WORD i;

    Delay(6);
    a = IntuitionBase->ActiveWindow;
    probe_s(what); probe_s(" -> ");
    for (i = 0; i < 4; i++)
        if (a && a == w[i]) {
            probe_ch('A' + i); probe_ch('\n');
            return;
        }
    probe_s(a == anchor ? "anchor\n" : a ? "other\n" : "none\n");
}

static void run(const char *name, const char *steps, BOOL activate)
{
    char s[4];
    WORD i;

    P_SECTION(name);
    ActivateWindow(anchor);
    Delay(6);
    for (i = 0; i < 4; i++)
        w[i] = OpenWindowTags(NULL, WA_Left, 20 + 90 * i, WA_Top, 40, WA_Width, 80, WA_Height, 40,
                              WA_CustomScreen, (ULONG)scr, WA_Activate, activate, WA_DragBar, TRUE, TAG_END);
    show("open");
    /* lower case activates, upper case closes, digits change the depth */
    for (; *steps; steps++) {
        s[0] = *steps; s[1] = 0;
        if (*steps <= '8') {
            /* 1-4: to the back, 5-8: to the front */
            if (*steps <= '4')
                WindowToBack(w[*steps - '1']);
            else
                WindowToFront(w[*steps - '5']);
        } else if (*steps >= 'a') {
            ActivateWindow(w[*steps - 'a']);
        } else {
            CloseWindow(w[*steps - 'A']);
            w[*steps - 'A'] = NULL;
        }
        show(s);
    }
    for (i = 3; i >= 0; i--)
        if (w[i]) {
            CloseWindow(w[i]);
            w[i] = NULL;
        }
    Delay(6);
}

int main(void)
{
    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    if (!IntuitionBase)
        return 20;
    scr = OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200, SA_Depth, 1, SA_DisplayID, 0x8000, TAG_END);
    scr2 = OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200, SA_Depth, 1, SA_DisplayID, 0x8000, SA_Behind, TRUE, TAG_END);
    if (!scr || !scr2)
        return 20;
    anchor = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)scr2, WA_Width, 100, WA_Height, 40, TAG_END);
    if (!anchor)
        return 20;
    run("close in order", "DCBA", TRUE);
    run("a, close", "aADCB", TRUE);
    run("a b, close both", "abBADC", TRUE);
    run("a b, close a first", "abABDC", TRUE);
    run("b, close d then b", "bDBAC", TRUE);
    run("a b a b, close b", "ababBADC", TRUE);
    run("c a d, close d, a", "cadDACB", TRUE);
    run("the active one again", "ddDCBA", TRUE);
    run("opened inactive, a b, close", "abBA", FALSE);
    run("opened inactive, c a b, close", "cabBAC", FALSE);
    run("d to the back, a, close", "4aADCB", TRUE);
    run("b to the front, a, close", "6aABDC", TRUE);
    run("inactive, b to the front, a, close", "6aABDC", FALSE);
    run("inactive, d and c to the back, a, close", "43aABCD", FALSE);
    CloseWindow(anchor);
    CloseScreen(scr2);
    CloseScreen(scr);
    probe_flush();
    return 0;
}
