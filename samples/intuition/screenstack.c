/*
 * screenstack.c - a short screen in front of the Workbench
 *
 * Opens a 320x60 lores screen at TopEdge 150 in front of the Workbench, as
 * Sculpt 3D's Observer opens its preview strip.  A monitor shows the
 * Workbench above it (AmigaOS 3.1: down to line 147, lines 148-149 and
 * everything below the screen's last line in its colour 0).  The window on
 * the screen reports clicks; the first click moves the screen up 50 lines,
 * the second ends the program.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include <string.h>
#include <stdio.h>

struct Library *IntuitionBase;
struct Library *GfxBase;

int main(void)
{
    struct NewScreen ns;
    struct NewWindow nw;
    struct Screen *scr;
    struct Window *win;
    int clicks = 0;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    OpenWorkBench();

    memset(&ns, 0, sizeof(ns));
    ns.TopEdge = 150;
    ns.Width = 320;
    ns.Height = 60;
    ns.Depth = 2;
    ns.DetailPen = 0;
    ns.BlockPen = 1;
    ns.Type = CUSTOMSCREEN;
    ns.DefaultTitle = (UBYTE *)"Stacked";
    scr = OpenScreen(&ns);
    if (!scr)
        return 20;
    SetRGB4(&scr->ViewPort, 0, 15, 0, 0);
    SetRGB4(&scr->ViewPort, 1, 0, 0, 0);
    SetRGB4(&scr->ViewPort, 2, 15, 15, 15);
    SetRGB4(&scr->ViewPort, 3, 0, 15, 0);

    memset(&nw, 0, sizeof(nw));
    nw.TopEdge = 12;
    nw.Width = 320;
    nw.Height = 48;
    nw.DetailPen = nw.BlockPen = (UBYTE)-1;
    nw.IDCMPFlags = IDCMP_MOUSEBUTTONS;
    nw.Flags = WFLG_BORDERLESS | WFLG_BACKDROP | WFLG_ACTIVATE;
    nw.Screen = scr;
    nw.Type = CUSTOMSCREEN;
    win = OpenWindow(&nw);
    if (win)
    {
        SetAPen(win->RPort, 3);
        RectFill(win->RPort, 40, 8, 279, 37);
        printf("ScreenStack: open top %d\n", scr->TopEdge); fflush(stdout);
        while (clicks < 2)
        {
            struct IntuiMessage *m;

            WaitPort(win->UserPort);
            while ((m = (struct IntuiMessage *)GetMsg(win->UserPort)))
            {
                if (m->Class == IDCMP_MOUSEBUTTONS && m->Code == SELECTDOWN)
                {
                    printf("ScreenStack: click %d %d\n", m->MouseX, m->MouseY); fflush(stdout);
                    if (++clicks == 1)
                    {
                        MoveScreen(scr, 0, -50);
                        printf("ScreenStack: moved top %d\n", scr->TopEdge); fflush(stdout);
                    }
                }
                ReplyMsg((struct Message *)m);
            }
        }
        CloseWindow(win);
    }
    CloseScreen(scr);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
