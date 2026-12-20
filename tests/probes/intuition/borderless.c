/*
 * Probe: the title strip of WFLG_BORDERLESS windows.  A borderless window
 * with a title, a drag bar or system gadgets still gets its title strip
 * filled (FILLPEN while active) between the gadgets, without frame lines,
 * and the title is drawn on that fill.  Turbo Silver opens such a window
 * ("Silver") on an old-look custom screen.  Pixel rows 0..11 of each
 * window are printed run-length encoded ("pen x count"), active and
 * after another window took the activation; on an old-look screen
 * (NewScreen, as 1.x programs open them) and a new-look one (SA_Pens).
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <utility/tagitem.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <inline/exec.h>
#include <inline/intuition.h>
#include <inline/graphics.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct Library *IntuitionBase;
struct Library *GfxBase;

#define G (WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET)

static void rows(struct Window *w, const char *tag)
{
    WORD x, y;

    probe_s(tag);
    probe_s(": border = ");
    probe_dec(w->BorderLeft); probe_ch(' ');
    probe_dec(w->BorderTop); probe_ch(' ');
    probe_dec(w->BorderRight); probe_ch(' ');
    probe_dec(w->BorderBottom);
    probe_ch('\n');
    for (y = 0; y < 12; y++)
    {
        LONG last = -1, run = 0;

        probe_s("  y");
        probe_dec(y);
        probe_s(" =");
        for (x = 0; x < w->Width; x++)
        {
            LONG p = ReadPixel(w->RPort, x, y);
            if (p == last)
                run++;
            else
            {
                if (last >= 0)
                {
                    probe_ch(' '); probe_dec(last); probe_ch('x'); probe_dec(run);
                }
                last = p;
                run = 1;
            }
        }
        probe_ch(' '); probe_dec(last); probe_ch('x'); probe_dec(run);
        probe_ch('\n');
    }
}

static void one(struct Screen *s, const char *name, ULONG flags, const char *title, UBYTE dp, UBYTE bp)
{
    struct NewWindow nw = {20, 30, 200, 30, 0, 1, 0, 0, NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN};
    struct NewWindow nw2 = {300, 120, 100, 30, 0, 1, 0, WFLG_ACTIVATE, NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN};
    struct Window *w, *w2;

    nw.Flags = flags | WFLG_ACTIVATE | WFLG_SMART_REFRESH;
    nw.Title = (UBYTE *)title;
    nw.Screen = s;
    nw.DetailPen = dp;
    nw.BlockPen = bp;
    nw2.Screen = s;

    P_SECTION(name);
    w = OpenWindow(&nw);
    if (!w)
    {
        probe_s("open failed\n");
        return;
    }
    Delay(25);
    rows(w, "active");
    w2 = OpenWindow(&nw2);
    Delay(25);
    rows(w, "inactive");
    if (w2)
        CloseWindow(w2);
    CloseWindow(w);
}

static void all(struct Screen *s, const char *look)
{
    static char name[64];
    static const struct {
        const char *name;
        ULONG flags;
        const char *title;
        UBYTE dp, bp;
    } cases[] = {
        { "borderless title gadgets", WFLG_BORDERLESS | G, "Silver", 0, 1 },
        { "borderless title",         WFLG_BORDERLESS,     "Silver", 0, 1 },
        { "borderless dragbar",       WFLG_BORDERLESS | WFLG_DRAGBAR, NULL, 0, 1 },
        { "borderless gadgets",       WFLG_BORDERLESS | G, NULL, 0, 1 },
        { "borderless pens 2/1",      WFLG_BORDERLESS | G, "Silver", 2, 1 },
        { "borderless pens ~0",       WFLG_BORDERLESS | G, "Silver", 0xFF, 0xFF },
        { "bordered title gadgets",   G,                   "Silver", 0, 1 },
    };
    int i;

    for (i = 0; i < (int)(sizeof(cases) / sizeof(cases[0])); i++)
    {
        char *d = name;
        const char *p;

        for (p = look; *p; p++) *d++ = *p;
        *d++ = ' ';
        for (p = cases[i].name; *p; p++) *d++ = *p;
        *d = 0;
        one(s, name, cases[i].flags, cases[i].title, cases[i].dp, cases[i].bp);
    }
}

int main(void)
{
    struct NewScreen ns = {0, 0, 640, 256, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL, (UBYTE *)"Probe", NULL, NULL};
    static UWORD pens[] = { (UWORD)~0 };
    struct TagItem tags[] = {
        { SA_Width, 640 }, { SA_Height, 256 }, { SA_Depth, 2 }, { SA_DisplayID, 0x8000 },
        { SA_Pens, (ULONG)pens }, { SA_Title, (ULONG)"Probe" }, { TAG_END, 0 }
    };
    struct Screen *s;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 39);
    if (!IntuitionBase || !GfxBase)
        return 20;

    s = OpenScreen(&ns);
    if (s)
    {
        all(s, "old");
        CloseScreen(s);
    }
    s = OpenScreenTagList(NULL, tags);
    if (s)
    {
        all(s, "new");
        CloseScreen(s);
    }
    probe_flush();

    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
