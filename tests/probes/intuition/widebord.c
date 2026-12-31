/*
 * Probe: the border of a window whose border gadgets make it much wider
 * than usual, on an old-look screen, active and inactive.  Express Paint
 * 2.0 keeps its tools in such borders and leaves parts of them uncovered.
 * Each line lists the pens along one row or column as runs.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/graphics.h>
#include <inline/intuition.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct GfxBase *GfxBase = NULL;
struct IntuitionBase *IntuitionBase = NULL;

static void run(struct RastPort *rp, const char *what, int at, int len, int column)
{
    int i, from = 0;
    LONG last = -1, p;

    probe_s(what); probe_dec(at); probe_ch(':');
    for (i = 0; i <= len; i++) {
        p = i == len ? -2 : column ? ReadPixel(rp, at, i) : ReadPixel(rp, i, at);
        if (p != last) {
            if (i) {
                probe_ch(' '); probe_dec(from); probe_ch('-'); probe_dec(i - 1); probe_ch('='); probe_dec(last);
            }
            from = i;
            last = p;
        }
    }
    probe_ch('\n');
}

static void show(struct Window *w)
{
    static const WORD rows[] = {0, 1, 5, 9, 10, 11, 14, 15, 16, 17, 60, 103, 104, 105, 118, 119};
    static const WORD cols[] = {0, 1, 2, 50, 166, 167, 168, 169, 170, 183, 197, 198, 199};
    int i;

    for (i = 0; i < (int)(sizeof(rows) / sizeof(rows[0])); i++)
        run(w->BorderRPort ? w->BorderRPort : w->RPort, "row ", rows[i], w->Width, 0);
    for (i = 0; i < (int)(sizeof(cols) / sizeof(cols[0])); i++)
        run(w->BorderRPort ? w->BorderRPort : w->RPort, "column ", cols[i], w->Height, 1);
}

int main(void)
{
    static struct Gadget g[3];
    struct NewScreen ns = {0, 0, 320, 200, 4, 0, 1, 0, CUSTOMSCREEN, NULL, (UBYTE *)"Screen", NULL, NULL};
    struct NewWindow nw = {10, 12, 200, 120, 0, 1, 0, 0, g, NULL, (UBYTE *)"Wide", NULL, NULL,
                           0, 0, 0, 0, CUSTOMSCREEN};
    static const ULONG flags[] = {WFLG_SMART_REFRESH | WFLG_NOCAREREFRESH | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET,
                                  WFLG_SMART_REFRESH | WFLG_NOCAREREFRESH,
                                  WFLG_SMART_REFRESH | WFLG_NOCAREREFRESH | WFLG_SIZEGADGET | WFLG_SIZEBRIGHT,
                                  WFLG_SMART_REFRESH | WFLG_NOCAREREFRESH | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET | WFLG_BORDERLESS,
                                  WFLG_SMART_REFRESH | WFLG_NOCAREREFRESH | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET | WFLG_BORDERLESS |
                                      WFLG_GIMMEZEROZERO};
    struct Screen *scr;
    struct Window *w, *other;
    int k;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    if (!GfxBase || !IntuitionBase || !(scr = OpenScreen(&ns)))
        return 20;
    /* right border: 32 wide; bottom border: 16 high; top border: 5 more */
    g[0].NextGadget = &g[1]; g[0].LeftEdge = -31; g[0].TopEdge = 30; g[0].Width = 32; g[0].Height = 10;
    g[0].Flags = GFLG_RELRIGHT | GFLG_GADGHNONE; g[0].Activation = GACT_RIGHTBORDER; g[0].GadgetType = GTYP_BOOLGADGET;
    g[1].NextGadget = &g[2]; g[1].LeftEdge = 20; g[1].TopEdge = -15; g[1].Width = 40; g[1].Height = 16;
    g[1].Flags = GFLG_RELBOTTOM | GFLG_GADGHNONE; g[1].Activation = GACT_BOTTOMBORDER; g[1].GadgetType = GTYP_BOOLGADGET;
    g[2].LeftEdge = 20; g[2].TopEdge = 10; g[2].Width = 40; g[2].Height = 5;
    g[2].Flags = GFLG_GADGHNONE; g[2].Activation = GACT_TOPBORDER; g[2].GadgetType = GTYP_BOOLGADGET;
    nw.Screen = scr;
    for (k = 0; k < 5; k++) {
        nw.Flags = flags[k];
        nw.FirstGadget = g;
        nw.LeftEdge = 10; nw.Width = 200;
        if (!(w = OpenWindow(&nw)))
            return 20;
        probe_s("== flags "); probe_hex(flags[k], 8); probe_s(" borders ");
        probe_dec(w->BorderLeft); probe_ch(' '); probe_dec(w->BorderTop); probe_ch(' ');
        probe_dec(w->BorderRight); probe_ch(' '); probe_dec(w->BorderBottom); probe_ch('\n');
        probe_s("-- inactive\n");
        Delay(5);
        show(w);
        ActivateWindow(w);
        Delay(10);
        probe_s("-- active\n");
        show(w);
        nw.Flags = WFLG_ACTIVATE | WFLG_NOCAREREFRESH; nw.FirstGadget = NULL; nw.LeftEdge = 230; nw.Width = 60;
        other = OpenWindow(&nw);
        Delay(10);
        probe_s("-- inactive again\n");
        run(w->BorderRPort ? w->BorderRPort : w->RPort, "row ", 60, w->Width, 0);
        run(w->BorderRPort ? w->BorderRPort : w->RPort, "column ", 183, w->Height, 1);
        if (other)
            CloseWindow(other);
        CloseWindow(w);
    }
    CloseScreen(scr);
    return 0;
}
