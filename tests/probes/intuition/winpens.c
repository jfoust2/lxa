/*
 * Probe: DetailPen and BlockPen of a window opened with pens -1 on screens
 * with different pens (Fish 804 TrueED: old-look scroll bars in the wrong
 * colour), and the screen's own two pens.
 */
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct Library *IntuitionBase;

static void run(const char *name, struct Screen *s)
{
    static struct NewWindow nw;
    static const struct { UBYTE d, b; } p[] = { { 255, 255 }, { 0, 1 }, { 255, 1 }, { 2, 255 }, { 3, 2 } };
    struct Window *w;
    WORD i;

    probe_s(name); probe_ch(':');
    if (!s) {
        probe_s(" NULL\n");
        return;
    }
    probe_s(" screen "); probe_dec(s->DetailPen); probe_ch(','); probe_dec(s->BlockPen); probe_s(" windows");
    for (i = 0; i < 6; i++) {
        memset(&nw, 0, sizeof(nw));
        nw.LeftEdge = 10; nw.TopEdge = 20; nw.Width = 100; nw.Height = 40; nw.Screen = s; nw.Type = CUSTOMSCREEN;
        if (i < 5) {
            nw.DetailPen = p[i].d; nw.BlockPen = p[i].b;
            w = OpenWindow(&nw);
        } else
            w = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Width, 100, WA_Height, 40, TAG_DONE);
        if (w) {
            probe_ch(' '); probe_dec(w->DetailPen); probe_ch(','); probe_dec(w->BlockPen);
            CloseWindow(w);
        }
    }
    probe_ch('\n');
    CloseScreen(s);
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    static struct ExtNewScreen ens;
    static UWORD none[] = { 0xffff };
    static UWORD full[] = { 3, 2, 1, 2, 1, 3, 1, 0, 2, 0xffff };
    static UWORD two[] = { 2, 3, 0xffff };
    static struct TagItem tf[] = { { SA_Pens, (ULONG)full }, { TAG_DONE, 0 } };
    static struct TagItem tn[] = { { SA_Pens, (ULONG)none }, { TAG_DONE, 0 } };

    IntuitionBase = OpenLibrary("intuition.library", 37);
    if (!IntuitionBase)
        return 20;
    run("OpenScreen 0,1", OpenScreen(&ns));
    ns.DetailPen = 2; ns.BlockPen = 3;
    run("OpenScreen 2,3", OpenScreen(&ns));
    ns.DetailPen = 255; ns.BlockPen = 255;
    run("OpenScreen -1,-1", OpenScreen(&ns));
    ns.DetailPen = 0; ns.BlockPen = 1;
    memcpy(&ens, &ns, sizeof(ns));
    ens.Type |= NS_EXTENDED; ens.Extension = tf;
    run("ExtNewScreen 0,1 full pens", OpenScreen((struct NewScreen *)&ens));
    ens.Extension = tn;
    run("ExtNewScreen 0,1 empty pens", OpenScreen((struct NewScreen *)&ens));
    ens.DetailPen = 2; ens.BlockPen = 0; ens.Extension = tf;
    run("ExtNewScreen 2,0 full pens", OpenScreen((struct NewScreen *)&ens));
    run("tags, no pens", OpenScreenTags(NULL, SA_Depth, 2, TAG_DONE));
    run("tags, empty pens", OpenScreenTags(NULL, SA_Depth, 2, SA_Pens, (ULONG)none, TAG_DONE));
    run("tags, two pens", OpenScreenTags(NULL, SA_Depth, 2, SA_Pens, (ULONG)two, TAG_DONE));
    run("tags, full pens", OpenScreenTags(NULL, SA_Depth, 2, SA_Pens, (ULONG)full, TAG_DONE));
    run("tags, detail 2, block 0, full pens", OpenScreenTags(NULL, SA_Depth, 2, SA_DetailPen, 2, SA_BlockPen, 0, SA_Pens, (ULONG)full, TAG_DONE));
    run("tags, detail 2, block 0", OpenScreenTags(NULL, SA_Depth, 2, SA_DetailPen, 2, SA_BlockPen, 0, TAG_DONE));
    run("LikeWorkbench", OpenScreenTags(NULL, SA_LikeWorkbench, TRUE, TAG_DONE));
    probe_flush();
    return 0;
}
