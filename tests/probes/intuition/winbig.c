/*
 * Probe: OpenWindow() with a window that does not fit its screen.
 * DynaCADD 2.00 opens its "Select Part" window on a 640x256 screen; on lxa
 * it appeared cut off at the bottom.  Prints, for several NewWindow boxes
 * on a 640x200 custom screen, whether the window opens and where: with
 * OpenWindow(), with tags only (WA_AutoAdjust defaults to TRUE there), and
 * with WA_AutoAdjust given the other way round.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/dos_protos.h>
#include <utility/tagitem.h>
#include "probe.h"

struct Library *IntuitionBase;

static int mode;

static void try(struct Screen *s, WORD l, WORD t, WORD w, WORD h, ULONG flags)
{
    struct TagItem tags[10];
    static struct NewWindow nw = { 0, 0, 0, 0, 0, 1, 0, 0, NULL, NULL, (UBYTE *)"big", NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
    struct Window *win;

    nw.LeftEdge = l; nw.TopEdge = t; nw.Width = w; nw.Height = h; nw.Screen = s;
    nw.Flags = flags | WFLG_SMART_REFRESH;
    probe_s("  "); probe_dec(l); probe_ch(','); probe_dec(t); probe_ch(' ');
    probe_dec(w); probe_ch('x'); probe_dec(h);
    probe_s(flags & WFLG_BACKDROP ? " backdrop: " : ": ");
    if (mode == 0)
        win = OpenWindow(&nw);
    else if (mode == 2)
    {
        tags[0].ti_Tag = WA_AutoAdjust; tags[0].ti_Data = TRUE; tags[1].ti_Tag = TAG_DONE;
        win = OpenWindowTagList(&nw, tags);
    }
    else
    {
        tags[0].ti_Tag = WA_Left; tags[0].ti_Data = (ULONG)(LONG)l;
        tags[1].ti_Tag = WA_Top; tags[1].ti_Data = (ULONG)(LONG)t;
        tags[2].ti_Tag = WA_Width; tags[2].ti_Data = (ULONG)(LONG)w;
        tags[3].ti_Tag = WA_Height; tags[3].ti_Data = (ULONG)(LONG)h;
        tags[4].ti_Tag = WA_CustomScreen; tags[4].ti_Data = (ULONG)s;
        tags[5].ti_Tag = WA_Flags; tags[5].ti_Data = nw.Flags;
        tags[6].ti_Tag = WA_Title; tags[6].ti_Data = (ULONG)"big";
        tags[7].ti_Tag = mode == 3 ? WA_AutoAdjust : TAG_IGNORE; tags[7].ti_Data = FALSE;
        tags[8].ti_Tag = TAG_DONE;
        win = OpenWindowTagList(NULL, tags);
    }
    if (win)
    {
        probe_s("opens at "); probe_dec(win->LeftEdge); probe_ch(','); probe_dec(win->TopEdge); probe_ch(' ');
        probe_dec(win->Width); probe_ch('x'); probe_dec(win->Height);
        CloseWindow(win);
    }
    else
        probe_s("NULL");
    probe_ch('\n');
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    struct Screen *s;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    static const char *names[] = { "OpenWindow(NewWindow)", "tags only", "NewWindow and WA_AutoAdjust TRUE",
                                   "tags only, WA_AutoAdjust FALSE" };

    for (mode = 0; mode < 4; mode++)
    {
        P_SECTION(names[mode]);
        if (!(s = OpenScreen(&ns)))
            continue;
        try(s, 0, 0, 640, 200, 0);
        try(s, 0, 0, 640, 201, 0);
        try(s, 0, 0, 641, 200, 0);
        try(s, 100, 0, 300, 290, 0);
        try(s, 100, 50, 300, 160, 0);
        try(s, 100, 150, 300, 100, 0);
        try(s, 500, 20, 200, 100, 0);
        try(s, 100, 210, 300, 50, 0);
        try(s, 700, 20, 100, 50, 0);
        try(s, -10, 20, 100, 50, 0);
        try(s, 20, -10, 100, 50, 0);
        try(s, 600, 190, 700, 300, 0);
        try(s, 10, 10, 0, 0, 0);
        try(s, 10, 10, 1, 1, 0);
        try(s, 0, 0, 700, 300, WFLG_BACKDROP | WFLG_BORDERLESS);
        try(s, 100, 0, 300, 290, WFLG_SIZEGADGET);
        CloseScreen(s);
    }
    probe_flush();
    return 0;
}
