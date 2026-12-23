/*
 * Probe: WA_ScreenTitle.  ToolMaker's Calculator opens its window on the
 * Workbench with WA_ScreenTitle "Calculator 1.14"; the screen bar shows
 * that text while the window is active.  Printed: Window->ScreenTitle and
 * Screen->Title / DefaultTitle for an active and an inactive window, with
 * a title, with a NULL title and without the tag.
 */
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;

static void str(const char *what, UBYTE *s)
{
    probe_s("  "); probe_s(what); probe_s(" = ");
    if (s) { probe_ch('"'); probe_s((char *)s); probe_ch('"'); } else probe_s("NULL");
    probe_ch('\n');
}

static void one(struct Screen *s, const char *what, ULONG tag, ULONG data, ULONG activate)
{
    struct Window *w;

    probe_s(what); probe_ch('\n');
    w = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Left, 10, WA_Top, 20, WA_Width, 200, WA_Height, 50,
                       WA_Title, (ULONG)"w", WA_Activate, activate, tag, data, TAG_DONE);
    if (!w) { probe_s("  no window\n"); return; }
    Delay(15);
    str("Window->ScreenTitle", w->ScreenTitle);
    str("Screen->Title", s->Title);
    str("Screen->DefaultTitle", s->DefaultTitle);
    CloseWindow(w);
    Delay(15);
    str("after CloseWindow: Screen->Title", s->Title);
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL, (UBYTE *)"screen", NULL, NULL };
    struct Screen *s;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    P_SECTION("WA_ScreenTitle");
    if ((s = OpenScreen(&ns)))
    {
        one(s, "active, WA_ScreenTitle \"mine\"", WA_ScreenTitle, (ULONG)"mine", TRUE);
        one(s, "inactive, WA_ScreenTitle \"mine\"", WA_ScreenTitle, (ULONG)"mine", FALSE);
        one(s, "active, WA_ScreenTitle NULL", WA_ScreenTitle, 0, TRUE);
        one(s, "active, no WA_ScreenTitle", TAG_IGNORE, 0, TRUE);
        CloseScreen(s);
    }
    probe_flush();
    return 0;
}
