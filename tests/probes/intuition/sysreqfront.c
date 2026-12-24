/*
 * Probe: a system requester on a screen that is not the front one.  Fish
 * 943 JIStoJi opens its own screen and then a file on a volume that is not
 * there; AmigaOS 3.1 shows the Workbench screen with "Please insert volume"
 * in front.  Prints which screen is in front before BuildSysRequest(),
 * while the requester is up and after FreeSysRequest().
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase;

static struct Screen *wb, *sa, *sb;

static void front(const char *label)
{
    struct Screen *s;
    ULONG lock;

    Delay(15);
    lock = LockIBase(0);
    s = IntuitionBase->FirstScreen;
    UnlockIBase(lock);
    probe_s(label);
    probe_s(": front = ");
    probe_s(s == wb ? "Workbench" : s == sa ? "A" : s == sb ? "B" : "other");
    probe_s(", then ");
    s = s ? s->NextScreen : NULL;
    probe_s(s == wb ? "Workbench" : s == sa ? "A" : s == sb ? "B" : s ? "other" : "none");
    probe_ch('\n');
}

static struct IntuiText body = { 0, 1, JAM1, 10, 8, NULL, (UBYTE *)"probe body", NULL };
static struct IntuiText pos = { 0, 1, JAM1, 6, 3, NULL, (UBYTE *)"Retry", NULL };
static struct IntuiText neg = { 0, 1, JAM1, 6, 3, NULL, (UBYTE *)"Cancel", NULL };

static void req(const char *label, struct Window *ref)
{
    struct Window *r;

    P_SECTION(label);
    front("before");
    r = BuildSysRequest(ref, &body, &pos, &neg, 0, 300, 60);
    if (r == NULL || r == (struct Window *)1) {
        probe_s("no requester window\n");
        return;
    }
    probe_s("requester screen = ");
    probe_s(r->WScreen == wb ? "Workbench" : r->WScreen == sa ? "A" : r->WScreen == sb ? "B" : "other");
    probe_ch('\n');
    front("requester up");
    FreeSysRequest(r);
    front("after FreeSysRequest");
}

int main(void)
{
    struct Window *wa;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    if (!IntuitionBase)
        return 20;
    wb = LockPubScreen(NULL);
    UnlockPubScreen(NULL, wb);

    sa = OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200, SA_Depth, 2,
                        SA_Title, (ULONG)"A", TAG_END);
    if (!sa)
        return 20;
    wa = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)sa, WA_Left, 10, WA_Top, 20,
                        WA_Width, 200, WA_Height, 60, WA_Title, (ULONG)"wa", TAG_END);
    if (!wa)
        return 20;

    req("requester without a window, screen A in front", NULL);
    req("the same again", NULL);
    req("requester for a window on the front screen", wa);

    sb = OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200, SA_Depth, 2,
                        SA_Title, (ULONG)"B", TAG_END);
    if (!sb)
        return 20;
    req("requester for a window on A, B in front", wa);
    req("requester without a window, B in front", NULL);

    ScreenToFront(wb);
    req("requester for a window on A, Workbench in front", wa);

    CloseWindow(wa);
    CloseScreen(sb);
    CloseScreen(sa);
    CloseLibrary((struct Library *)IntuitionBase);
    probe_flush();
    return 0;
}
