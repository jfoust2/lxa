/*
 * Probe: WA_Flags together with the boolean window tags, in both orders
 * (Fish 929 WBvwm gives WA_CloseGadget and WA_DepthGadget first), and the
 * NewWindow's flags with both.
 */
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct Library *IntuitionBase;

static void run(const char *name, struct NewWindow *nw, ULONG t1, ULONG d1, ULONG t2, ULONG d2, ULONG t3, ULONG d3)
{
    struct Window *w = OpenWindowTags(nw, t1, d1, t2, d2, t3, d3, TAG_DONE);

    probe_s(name); probe_s(": ");
    if (w) {
        probe_hex(w->Flags & 0x0FFFFFFF & ~(WFLG_WINDOWACTIVE | WFLG_HASZOOM | WFLG_ZOOMED), 8);
        CloseWindow(w);
    } else
        probe_s("NULL");
    probe_ch('\n');
}

int main(void)
{
    static struct NewWindow nw = { 10, 20, 200, 60, 0, 1, 0, WFLG_DRAGBAR | WFLG_SIZEGADGET, NULL, NULL,
                                   (UBYTE *)"NW", NULL, NULL, 50, 30, 300, 100, WBENCHSCREEN };
    static const struct { const char *n; ULONG tag, flag; } b[] = {
        { "SizeGadget", WA_SizeGadget, WFLG_SIZEGADGET }, { "DragBar", WA_DragBar, WFLG_DRAGBAR },
        { "DepthGadget", WA_DepthGadget, WFLG_DEPTHGADGET }, { "CloseGadget", WA_CloseGadget, WFLG_CLOSEGADGET },
        { "Backdrop", WA_Backdrop, WFLG_BACKDROP }, { "ReportMouse", WA_ReportMouse, WFLG_REPORTMOUSE },
        { "NoCareRefresh", WA_NoCareRefresh, WFLG_NOCAREREFRESH }, { "Borderless", WA_Borderless, WFLG_BORDERLESS },
        { "Activate", WA_Activate, WFLG_ACTIVATE }, { "RMBTrap", WA_RMBTrap, WFLG_RMBTRAP },
        { "SimpleRefresh", WA_SimpleRefresh, WFLG_SIMPLE_REFRESH }, { "SmartRefresh", WA_SmartRefresh, 0 },
        { "SizeBRight", WA_SizeBRight, WFLG_SIZEBRIGHT }, { "SizeBBottom", WA_SizeBBottom, WFLG_SIZEBBOTTOM },
        { "GimmeZeroZero", WA_GimmeZeroZero, WFLG_GIMMEZEROZERO }, { "NewLookMenus", WA_NewLookMenus, WFLG_NEWLOOKMENUS },
    };
    WORD i;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    if (!IntuitionBase)
        return 20;
    for (i = 0; i < 16; i++) {
        ULONG other = WFLG_REPORTMOUSE | WFLG_NOCAREREFRESH;

        P_SECTION(b[i].n);
        run("TRUE, then Flags", NULL, b[i].tag, TRUE, WA_Flags, other, WA_Width, 200);
        run("Flags, then TRUE", NULL, WA_Flags, other, b[i].tag, TRUE, WA_Width, 200);
        run("FALSE, then Flags with it", NULL, b[i].tag, FALSE, WA_Flags, other | b[i].flag, WA_Width, 200);
        run("Flags with it, then FALSE", NULL, WA_Flags, other | b[i].flag, b[i].tag, FALSE, WA_Width, 200);
    }
    P_SECTION("NewWindow with drag bar and size gadget");
    run("no tags", &nw, TAG_IGNORE, 0, TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("Flags close", &nw, WA_Flags, WFLG_CLOSEGADGET, TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("DragBar FALSE", &nw, WA_DragBar, FALSE, TAG_IGNORE, 0, TAG_IGNORE, 0);
    run("DepthGadget TRUE, Flags close", &nw, WA_DepthGadget, TRUE, WA_Flags, WFLG_CLOSEGADGET, TAG_IGNORE, 0);
    run("Flags twice", &nw, WA_Flags, WFLG_CLOSEGADGET, WA_Flags, WFLG_DEPTHGADGET, TAG_IGNORE, 0);
    probe_flush();
    return 0;
}
