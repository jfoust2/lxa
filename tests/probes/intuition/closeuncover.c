/*
 * Probe: what closing a window repaints.  A simple-refresh window and the
 * screen's title bar are partly covered by a second window, which is then
 * closed.  Prints the IDCMP messages the window behind gets and the pens of
 * the title bar where the closed window was.  Sculpt 3D's file requester
 * opens over the title bar; lxa left a hole in the bar when it closed.
 */
#include <exec/memory.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <string.h>
#include "idump.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct Screen *g_scr;

static struct Window *open_at(WORD x, WORD y, WORD w, WORD h, ULONG flags, ULONG idcmp,
                              const char *title)
{
    struct NewWindow nw;

    memset(&nw, 0, sizeof(nw));
    nw.LeftEdge = x;
    nw.TopEdge = y;
    nw.Width = w;
    nw.Height = h;
    nw.DetailPen = nw.BlockPen = (UBYTE)-1;
    nw.IDCMPFlags = idcmp;
    nw.Flags = flags;
    nw.Title = (UBYTE *)title;
    nw.Screen = g_scr;
    nw.Type = PUBLICSCREEN;
    return OpenWindow(&nw);
}

static void drain(struct Window *w, const char *what)
{
    struct IntuiMessage *m;

    Delay(10);
    probe_s(what);
    probe_s(":");
    while ((m = (struct IntuiMessage *)GetMsg(w->UserPort)))
    {
        if (m->Class == IDCMP_REFRESHWINDOW)
            probe_s(" refresh");
        else
            ps_kx(" class", m->Class, 8);
        ReplyMsg((struct Message *)m);
    }
    probe_ch('\n');
}

/* pens along the title bar row 'y', one sample per 20 pixels */
static void bar_row(WORD y)
{
    WORD x;

    probe_s("bar");
    ps_kv("y", y);
    probe_s(":");
    for (x = 0; x < 400; x += 20)
    {
        probe_ch(' ');
        probe_dec(ReadPixel(&g_scr->RastPort, x, y));
    }
    probe_ch('\n');
}

int main(void)
{
    struct Window *back, *front;

    IntuitionBase = OpenLibrary("intuition.library", 36);
    GfxBase = OpenLibrary("graphics.library", 36);
    if (!IntuitionBase || !GfxBase)
        return 20;
    g_scr = LockPubScreen(NULL);

    back = open_at(20, 40, 300, 120, WFLG_SIMPLE_REFRESH | WFLG_DRAGBAR,
                   IDCMP_REFRESHWINDOW, "back");
    if (!back)
        return 20;
    Delay(20);
    drain(back, "back opened");
    bar_row(0);
    bar_row(g_scr->BarHeight);

    front = open_at(60, 0, 200, 100, WFLG_SMART_REFRESH | WFLG_BORDERLESS,
                    0, NULL);
    if (!front)
        return 20;
    SetRast(front->RPort, 3);
    Delay(20);
    drain(back, "front opened");
    bar_row(0);

    CloseWindow(front);
    drain(back, "front closed");
    bar_row(0);
    bar_row(g_scr->BarHeight);

    CloseWindow(back);
    UnlockPubScreen(NULL, g_scr);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
