/*
 * Probe: SetWindowTitles() with -1 for the window's title, after the
 * program changed the title's text in place (Fish 517 Hex) or
 * Window->Title itself: what is redrawn. Counts the title's text pixels.
 */
#include <intuition/intuition.h>
#include <graphics/gfx.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct Window *w;
static UBYTE title[40];

static void show(const char *what)
{
    struct RastPort *rp = &w->WScreen->RastPort;
    ULONG sum = 0;
    WORD x, y, n = 0;

    Delay(5);
    for (y = 0; y < 11; y++)
        for (x = 0; x < 200; x++) {
            LONG p = ReadPixel(rp, w->LeftEdge + x, w->TopEdge + y);
            sum = sum * 5 + p;
            if (p == 1)
                n++;
        }
    probe_s(what); probe_s(": "); probe_dec(n); probe_ch(' '); probe_hex(sum, 8); probe_ch('\n');
}

static void run(const char *name, ULONG flags, BOOL active)
{
    P_SECTION(name);
    title[0] = 0;
    w = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 30, WA_Width, 300, WA_Height, 40,
                       WA_Title, (ULONG)title, WA_Flags, flags | (active ? WFLG_ACTIVATE : 0), TAG_END);
    if (!w)
        return;
    show("open");
    strcpy((char *)title, "First text");
    SetWindowTitles(w, (UBYTE *)-1, (UBYTE *)-1);
    show("text changed, -1 -1");
    SetWindowTitles(w, (UBYTE *)-1, (UBYTE *)"Screen");
    show("-1 and a screen title");
    strcpy((char *)title, "Other");
    SetWindowTitles(w, (UBYTE *)-1, (UBYTE *)"Screen");
    show("text changed, the same screen title");
    strcpy((char *)title, "A third one");
    SetWindowTitles(w, (UBYTE *)-1, NULL);
    show("text changed, screen title NULL");
    w->Title = (UBYTE *)"A field";
    SetWindowTitles(w, (UBYTE *)-1, (UBYTE *)-1);
    show("Window->Title changed, -1 -1");
    SetWindowTitles(w, NULL, (UBYTE *)-1);
    show("NULL");
    CloseWindow(w);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    run("active", WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET, TRUE);
    run("inactive", WFLG_CLOSEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET, FALSE);
    run("no gadgets", 0, TRUE);
    probe_flush();
    return 0;
}
