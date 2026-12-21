/*
 * Probe: window fields programs read directly after changing them through
 * Intuition (AROS PR 2841: a program read Window->IDCMPFlags and
 * ->MenuStrip and found stale values).  ModifyIDCMP, SetMenuStrip,
 * ClearMenuStrip, SetWindowTitles and WindowLimits.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <inline/exec.h>
#include <inline/intuition.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase = NULL;

static struct IntuiText itext = {0, 1, JAM2, 0, 1, NULL, (UBYTE *)"Quit", NULL};
static struct MenuItem item = {NULL, 0, 0, 80, 10, ITEMTEXT | ITEMENABLED | HIGHCOMP, 0,
                               (APTR)&itext, NULL, 0, NULL, 0};
static struct Menu menu = {NULL, 0, 0, 60, 10, MENUENABLED, (BYTE *)"Project", &item, 0, 0, 0, 0};

int main(void)
{
    struct Window *w;
    static UBYTE t1[] = "first", t2[] = "second", s1[] = "screen";

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    if (!IntuitionBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 30, WA_Width, 200, WA_Height, 80,
                       WA_Title, (ULONG)t1, WA_DragBar, TRUE, WA_SizeGadget, TRUE,
                       WA_IDCMP, IDCMP_CLOSEWINDOW, TAG_DONE);
    if (!w)
        return 20;

    P_SECTION("ModifyIDCMP");
    P_HEX("IDCMPFlags at open", w->IDCMPFlags);
    P_NULL("UserPort at open", w->UserPort);
    ModifyIDCMP(w, IDCMP_CLOSEWINDOW | IDCMP_MOUSEBUTTONS | IDCMP_MENUPICK);
    P_HEX("IDCMPFlags after ModifyIDCMP", w->IDCMPFlags);
    ModifyIDCMP(w, 0);
    P_HEX("IDCMPFlags after ModifyIDCMP(0)", w->IDCMPFlags);
    P_NULL("UserPort after ModifyIDCMP(0)", w->UserPort);
    ModifyIDCMP(w, IDCMP_RAWKEY);
    P_HEX("IDCMPFlags after ModifyIDCMP(RAWKEY)", w->IDCMPFlags);
    P_NULL("UserPort again", w->UserPort);

    P_SECTION("menus");
    P_NULL("MenuStrip at open", w->MenuStrip);
    SetMenuStrip(w, &menu);
    P_BOOL("MenuStrip after SetMenuStrip", w->MenuStrip == &menu);
    ClearMenuStrip(w);
    P_NULL("MenuStrip after ClearMenuStrip", w->MenuStrip);
    SetMenuStrip(w, &menu);
    ResetMenuStrip(w, &menu);
    P_BOOL("MenuStrip after ResetMenuStrip", w->MenuStrip == &menu);
    ClearMenuStrip(w);

    P_SECTION("titles and limits");
    SetWindowTitles(w, t2, s1);
    P_BOOL("Title is the new string", w->Title == t2);
    P_BOOL("ScreenTitle is the new string", w->ScreenTitle == s1);
    SetWindowTitles(w, (UBYTE *)~0, NULL);
    P_BOOL("Title unchanged by ~0", w->Title == t2);
    P_NULL("ScreenTitle after NULL", w->ScreenTitle);
    P_BOOL("WindowLimits", WindowLimits(w, 100, 40, 400, 200));
    P_LONG("MinWidth", w->MinWidth);
    P_LONG("MinHeight", w->MinHeight);
    P_LONG("MaxWidth", w->MaxWidth);
    P_LONG("MaxHeight", w->MaxHeight);
    P_BOOL("WindowLimits min above size", WindowLimits(w, 300, 50, 400, 200));
    P_LONG("MinWidth after failed", w->MinWidth);
    P_LONG("MinHeight after failed", w->MinHeight);
    P_BOOL("WindowLimits 0 keeps, 120 min", WindowLimits(w, 120, 0, 0, 0));
    P_LONG("MinWidth", w->MinWidth);
    P_LONG("MinHeight", w->MinHeight);
    P_LONG("MaxWidth", w->MaxWidth);
    P_BOOL("WindowLimits max below size", WindowLimits(w, 0, 0, 150, 300));
    P_LONG("MaxWidth after", w->MaxWidth);
    P_LONG("MaxHeight after", w->MaxHeight);
    P_BOOL("WindowLimits max height below size", WindowLimits(w, 0, 0, 0, 60));
    P_LONG("MaxHeight after", w->MaxHeight);
    P_BOOL("WindowLimits max below min", WindowLimits(w, 0, 0, 110, 0));
    P_LONG("MaxWidth after", w->MaxWidth);
    P_LONG("Width", w->Width);
    P_LONG("Height", w->Height);

    CloseWindow(w);
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
