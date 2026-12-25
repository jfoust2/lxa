/*
 * Probe: which screen a window opens on when WA_CustomScreen, WA_PubScreen
 * and WA_PubScreenName are given together, also as NULL (Fish 924
 * HD_Frequency: WA_CustomScreen, then WA_PubScreen NULL).
 */
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
static struct Screen *own, *wb;

static void run(const char *name, struct NewWindow *nw, ULONG t1, ULONG d1, ULONG t2, ULONG d2, ULONG t3, ULONG d3)
{
    struct Window *w = OpenWindowTags(nw, t1, d1, t2, d2, t3, d3, WA_Width, 100, WA_Height, 40, TAG_DONE);

    probe_s(name); probe_s(": ");
    probe_s(!w ? "NULL" : w->WScreen == own ? "own" : w->WScreen == wb ? "Workbench" : "other");
    if (w) {
        probe_ch(' '); probe_hex(w->Flags & 0x0FFFFFFF, 8);
        CloseWindow(w);
    }
    probe_ch('\n');
}

int main(void)
{
    static struct NewWindow nw = { 10, 20, 100, 60, 0, 1, 0, WFLG_DRAGBAR, NULL, NULL,
                                   (UBYTE *)"NW", NULL, NULL, 50, 30, 300, 100, CUSTOMSCREEN };

    IntuitionBase = OpenLibrary("intuition.library", 37);
    if (!IntuitionBase || !(wb = LockPubScreen(NULL)))
        return 20;
    own = OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200, SA_Depth, 1, SA_DisplayID, 0x8000, SA_Behind, TRUE, TAG_DONE);
    if (!own)
        return 20;
    run("Custom", NULL, WA_CustomScreen, (ULONG)own, TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("Custom, Pub NULL", NULL, WA_CustomScreen, (ULONG)own, WA_PubScreen, 0, TAG_IGNORE, 0);
    run("Pub NULL, Custom", NULL, WA_PubScreen, 0, WA_CustomScreen, (ULONG)own, TAG_IGNORE, 0);
    run("Custom, Pub wb", NULL, WA_CustomScreen, (ULONG)own, WA_PubScreen, (ULONG)wb, TAG_IGNORE, 0);
    run("Pub wb, Custom", NULL, WA_PubScreen, (ULONG)wb, WA_CustomScreen, (ULONG)own, TAG_IGNORE, 0);
    run("Custom NULL", NULL, WA_CustomScreen, 0, TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("Custom NULL, Pub wb", NULL, WA_CustomScreen, 0, WA_PubScreen, (ULONG)wb, TAG_IGNORE, 0);
    run("Custom NULL, Pub NULL", NULL, WA_CustomScreen, 0, WA_PubScreen, 0, TAG_IGNORE, 0);
    run("Pub own", NULL, WA_PubScreen, (ULONG)own, TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("Custom, PubName Workbench", NULL, WA_CustomScreen, (ULONG)own, WA_PubScreenName, (ULONG)"Workbench", TAG_IGNORE, 0);
    run("PubName Workbench, Custom", NULL, WA_PubScreenName, (ULONG)"Workbench", WA_CustomScreen, (ULONG)own, TAG_IGNORE, 0);
    run("Custom, PubName NULL", NULL, WA_CustomScreen, (ULONG)own, WA_PubScreenName, 0, TAG_IGNORE, 0);
    run("PubName missing, Custom", NULL, WA_PubScreenName, (ULONG)"NoSuch", WA_CustomScreen, (ULONG)own, TAG_IGNORE, 0);
    run("Custom, PubName missing", NULL, WA_CustomScreen, (ULONG)own, WA_PubScreenName, (ULONG)"NoSuch", TAG_IGNORE, 0);
    run("Custom, PubName missing, FallBack", NULL, WA_CustomScreen, (ULONG)own, WA_PubScreenName, (ULONG)"NoSuch", WA_PubScreenFallBack, TRUE);
    run("Pub own, PubName Workbench", NULL, WA_PubScreen, (ULONG)own, WA_PubScreenName, (ULONG)"Workbench", TAG_IGNORE, 0);
    run("PubName Workbench, Pub own", NULL, WA_PubScreenName, (ULONG)"Workbench", WA_PubScreen, (ULONG)own, TAG_IGNORE, 0);
    run("NewWindow custom, no screen, Pub wb", &nw, WA_PubScreen, (ULONG)wb, TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("NewWindow custom, no screen, PubName", &nw, WA_PubScreenName, (ULONG)"Workbench", TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("NewWindow custom, no screen, Custom", &nw, WA_CustomScreen, (ULONG)own, TAG_IGNORE, 0, TAG_IGNORE, 0);
    nw.Type = WBENCHSCREEN;
    run("NewWindow Workbench, Pub own", &nw, WA_PubScreen, (ULONG)own, TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("NewWindow Workbench, Custom own", &nw, WA_CustomScreen, (ULONG)own, TAG_IGNORE, 0, TAG_IGNORE, 0);
    nw.Type = CUSTOMSCREEN;
    nw.Screen = own;
    run("NewWindow own", &nw, TAG_IGNORE, 0, TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("NewWindow own, Pub NULL", &nw, WA_PubScreen, 0, TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("NewWindow own, Pub wb", &nw, WA_PubScreen, (ULONG)wb, TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("NewWindow own, Custom NULL", &nw, WA_CustomScreen, 0, TAG_IGNORE, 0, TAG_IGNORE, 0);
    CloseScreen(own);
    UnlockPubScreen(NULL, wb);
    probe_flush();
    return 0;
}
