/*
 * Probe: the WA_Zoom box of a window against its size limits, and what the
 * second ZipWindow() goes back to. MultiView passes a box of zeros.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/intuition.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;
struct IntuitionBase *IntuitionBase = NULL;

static void box(struct Window *w)
{
    probe_ch(' '); probe_dec(w->LeftEdge); probe_ch(','); probe_dec(w->TopEdge);
    probe_ch(' '); probe_dec(w->Width); probe_ch('x'); probe_dec(w->Height);
}

int main(void)
{
    static const WORD z[][4] = { { 0, 0, 0, 0 }, { 0, 0, 1, 1 }, { 30, 20, 50, 30 }, { 30, 20, 100, 30 }, { 30, 20, 50, 60 }, { 30, 20, 79, 48 },
                                 { 30, 20, 300, 150 }, { 30, 20, 120, 60 }, { -1, -1, 120, 60 }, { 600, 190, 120, 60 }, { 30, 20, -1, -1 }, { 30, 20, 800, 300 }, { 5, 5, 0, 60 } };
    WORD c[4];
    int i, k;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    for (k = 0; k < 3; k++)
    {
        P_SECTION(k == 0 ? "limits 80x48 to 200x100" : k == 1 ? "no limits given" : "no size gadget, limits 80x48 to 200x100");
        for (i = 0; i < sizeof z / sizeof z[0]; i++)
        {
            struct TagItem t[] = { { WA_Left, 40 }, { WA_Top, 30 }, { WA_Width, 150 }, { WA_Height, 80 }, { WA_Zoom, (ULONG)c }, { WA_DragBar, TRUE }, { WA_DepthGadget, TRUE },
                                   { WA_SizeGadget, k != 2 }, { WA_MinWidth, 80 }, { WA_MinHeight, 48 }, { WA_MaxWidth, 200 }, { WA_MaxHeight, 100 }, { TAG_DONE } };
            struct Window *w;
            int n;
            for (n = 0; n < 4; n++) c[n] = z[i][n];
            if (k == 1) t[8].ti_Tag = TAG_DONE;
            probe_s("  zoom "); for (n = 0; n < 4; n++) { probe_dec(c[n]); probe_ch(n < 3 ? ' ' : ':'); }
            if (!(w = OpenWindowTagList(NULL, t))) { probe_s(" no window\n"); continue; }
            ZipWindow(w); Delay(10); box(w);
            probe_s(" then"); ZipWindow(w); Delay(10); box(w);
            probe_s(" then"); ZipWindow(w); Delay(10); box(w);
            probe_ch('\n');
            CloseWindow(w);
        }
    }
    P_SECTION("ChangeWindowBox, with a size gadget, without one");
    for (k = 0; k < 2; k++) for (i = 0; i < 9; i++)
    {
        static const WORD b[][4] = { { 600, 190, 120, 60 }, { 30, 20, 800, 300 }, { -10, -10, 100, 50 }, { 30, 20, 620, 100 }, { 30, 200, 100, 100 }, { 30, 20, 640, 256 }, { 0, 0, 641, 20 }, { -1, -1, 60, 30 }, { 30, 20, -5, 0 } };
        struct TagItem t[] = { { WA_Left, 40 }, { WA_Top, 30 }, { WA_Width, 150 }, { WA_Height, 80 }, { WA_DragBar, TRUE }, { WA_SizeGadget, !k }, { TAG_DONE } };
        struct Window *w = OpenWindowTagList(NULL, t);
        int n;
        probe_s("  box "); for (n = 0; n < 4; n++) { probe_dec(b[i][n]); probe_ch(n < 3 ? ' ' : ':'); }
        ChangeWindowBox(w, b[i][0], b[i][1], b[i][2], b[i][3]); Delay(10); box(w); probe_ch('\n');
        CloseWindow(w);
    }
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
