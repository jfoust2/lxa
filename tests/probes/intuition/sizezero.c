/*
 * Probe: the messages of SizeWindow(), MoveWindow(), ChangeWindowBox() and
 * ZipWindow() when nothing changes.  Fish 608 FastLife calls
 * SizeWindow(w, 0, 0) and waits for a message at the window's port before
 * it opens its screen; with none coming lxa left it waiting for ever.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;

static void msgs(struct Window *w, const char *what)
{
    struct IntuiMessage *im;

    Delay(10);
    probe_s(what); probe_ch(':');
    while ((im = (struct IntuiMessage *)GetMsg(w->UserPort)) != NULL) {
        probe_s(im->Class == IDCMP_NEWSIZE ? " NEWSIZE" : im->Class == IDCMP_CHANGEWINDOW ? " CHANGEWINDOW" :
                im->Class == IDCMP_REFRESHWINDOW ? " REFRESHWINDOW" : im->Class == IDCMP_SIZEVERIFY ? " SIZEVERIFY" : " other");
        probe_ch('/'); probe_dec(im->Code);
        ReplyMsg((struct Message *)im);
    }
    probe_s(" | "); probe_dec(w->LeftEdge); probe_ch(','); probe_dec(w->TopEdge); probe_ch(' ');
    probe_dec(w->Width); probe_ch('x'); probe_dec(w->Height); probe_ch('\n');
}

static void run(const char *name, ULONG flags)
{
    struct Window *w = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 200, WA_Height, 60,
        WA_MinWidth, 100, WA_MinHeight, 40, WA_MaxWidth, 220, WA_MaxHeight, 80, WA_Flags, flags,
        WA_IDCMP, IDCMP_NEWSIZE | IDCMP_CHANGEWINDOW | IDCMP_REFRESHWINDOW | IDCMP_SIZEVERIFY, TAG_END);

    P_SECTION(name);
    if (!w)
        return;
    msgs(w, "opened");
    SizeWindow(w, 0, 0);                    msgs(w, "SizeWindow 0,0");
    SizeWindow(w, 10, 10);                  msgs(w, "SizeWindow 10,10");
    SizeWindow(w, -10, 0);                  msgs(w, "SizeWindow -10,0");
    SizeWindow(w, 100, 100);                msgs(w, "SizeWindow 100,100 (limited)");
    SizeWindow(w, 100, 100);                msgs(w, "SizeWindow 100,100 at the limit");
    MoveWindow(w, 0, 0);                    msgs(w, "MoveWindow 0,0");
    MoveWindow(w, 5, 5);                    msgs(w, "MoveWindow 5,5");
    ChangeWindowBox(w, w->LeftEdge, w->TopEdge, w->Width, w->Height); msgs(w, "ChangeWindowBox, same box");
    ChangeWindowBox(w, 30, 30, w->Width, w->Height); msgs(w, "ChangeWindowBox, moved");
    ChangeWindowBox(w, 30, 30, 150, 50);    msgs(w, "ChangeWindowBox, sized");
    MoveWindow(w, -100, 0);                 msgs(w, "MoveWindow -100,0 (beyond the edge)");
    WindowToFront(w);                       msgs(w, "WindowToFront of the front window");
    CloseWindow(w);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    if (!IntuitionBase)
        return 20;
    run("smart refresh, size gadget", WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_ACTIVATE);
    run("simple refresh, no size gadget", WFLG_DRAGBAR | WFLG_SIMPLE_REFRESH | WFLG_ACTIVATE);
    probe_flush();
    return 0;
}
