/*
 * Probe: where a screen opened with SCREENBEHIND (OpenScreen) or SA_Behind
 * (OpenScreenTags) goes in the screen list.  Fish 769 ALook opens its
 * 640x256x1 CUSTOMBITMAP screen behind and then an ASL requester on the
 * Workbench: on 3.1 the requester is in front.  The probe opens a screen
 * of its own first, so other open screens do not change the output.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase;
struct Library *GfxBase;

static void place(const char *label, struct Screen *s)
{
    struct Screen *t, *last = NULL;
    ULONG lock = LockIBase(0);

    for (t = IntuitionBase->FirstScreen; t; t = t->NextScreen)
        last = t;
    probe_s(label);
    probe_s(": first ");
    probe_s(IntuitionBase->FirstScreen == s ? "yes" : "no");
    probe_s(", last ");
    probe_s(last == s ? "yes" : "no");
    UnlockIBase(lock);
    probe_s(", VP_HIDE ");
    probe_s((s->ViewPort.Modes & VP_HIDE) ? "set" : "clear");
    probe_ch('\n');
}

int main(void)
{
    struct NewScreen ns = {0, 0, 640, 256, 1, 0, 1, HIRES,
                           CUSTOMSCREEN | SCREENBEHIND | SCREENQUIET, NULL,
                           (UBYTE *)"behind", NULL, NULL};
    struct Screen *f, *a, *b, *c;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;

    /* a screen of our own in front, whatever else is open */
    f = OpenScreenTags(NULL, SA_Width, 320, SA_Height, 200, SA_Depth, 1,
                       SA_Quiet, TRUE, TAG_END);
    if (!f)
        return 20;

    P_SECTION("screens opened behind");
    a = OpenScreen(&ns);
    if (a)
        place("OpenScreen SCREENBEHIND", a);
    else
        probe_s("OpenScreen SCREENBEHIND failed\n");

    b = OpenScreenTags(NULL, SA_Width, 320, SA_Height, 200, SA_Depth, 1,
                       SA_Behind, TRUE, SA_Quiet, TRUE, TAG_END);
    if (b)
        place("OpenScreenTags SA_Behind", b);
    else
        probe_s("OpenScreenTags SA_Behind failed\n");

    c = OpenScreenTags(NULL, SA_Width, 320, SA_Height, 200, SA_Depth, 1,
                       SA_Quiet, TRUE, TAG_END);
    if (c) {
        place("OpenScreenTags in front", c);
        CloseScreen(c);
    }
    if (a) {
        ScreenToFront(a);
        place("after ScreenToFront", a);
    }
    if (b)
        CloseScreen(b);
    if (a)
        CloseScreen(a);
    CloseScreen(f);
    CloseLibrary(GfxBase);
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
