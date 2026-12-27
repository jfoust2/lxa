/*
 * Probe: the BitMaps of a screen while a program swaps them, for a plain
 * screen and a CUSTOMBITMAP one: who points where after
 * RasInfo->BitMap = own bitmap + MakeScreen() + RethinkDisplay() (1.x
 * double buffering) and after ChangeScreenBuffer().
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/gfx.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

#define W 320
#define H 200

static struct Screen *s;
static struct Window *w;
static struct BitMap *orig, *bufbm, two;
static PLANEPTR origplane;

static void who(const char *what, struct BitMap *bm)
{
    probe_ch(' '); probe_s(what); probe_ch('=');
    if (!bm) probe_s("NULL");
    else if (bm == &s->BitMap) probe_s("embedded");
    else if (bm == orig) probe_s("orig");
    else if (bm == &two) probe_s("two");
    else if (bm == bufbm) probe_s("buffer");
    else probe_s("other");
    if (!bm) return;
    probe_ch('/');
    if (bm->Planes[0] == origplane) probe_s("p-orig");
    else if (bm->Planes[0] == two.Planes[0]) probe_s("p-two");
    else if (bufbm && bm->Planes[0] == bufbm->Planes[0]) probe_s("p-buffer");
    else probe_s("p-other");
}

static void show(const char *what)
{
    probe_s("  "); probe_s(what); probe_ch(':');
    who("embedded", &s->BitMap);
    who("rp", s->RastPort.BitMap);
    who("rasinfo", s->ViewPort.RasInfo->BitMap);
    who("bar", s->BarLayer->rp->BitMap);
    who("window", w->RPort->BitMap);
    who("wlayer", w->WLayer->rp->BitMap);
    probe_ch('\n');
}

static void run(const char *name, struct BitMap *custom)
{
    struct NewScreen ns = { 0, 0, W, H, 2, 0, 1, 0, CUSTOMSCREEN, NULL, (UBYTE *)"Screen", NULL, NULL };
    struct ScreenBuffer *a, *b;

    P_SECTION(name);
    if (custom) { ns.Type |= CUSTOMBITMAP; ns.CustomBitMap = custom; }
    bufbm = NULL;
    s = OpenScreen(&ns);
    if (!s) { probe_s("  no screen\n"); return; }
    w = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Left, 10, WA_Top, 20, WA_Width, 100, WA_Height, 50, TAG_END);
    orig = s->ViewPort.RasInfo->BitMap;
    origplane = orig->Planes[0];
    show("open");
    s->ViewPort.RasInfo->BitMap = &two;
    WaitTOF(); WaitTOF();
    show("RasInfo->BitMap = two");
    MakeScreen(s);
    show("MakeScreen");
    RethinkDisplay();
    show("RethinkDisplay");
    SetAPen(&s->RastPort, 1);
    RectFill(&s->RastPort, 0, 150, 15, 150);
    probe_s("  screen rp draws into ");
    probe_s(((UWORD *)(two.Planes[0] + 150 * 40))[0] == 0xffff ? "two" : "orig"); probe_ch('\n');
    ((UWORD *)(two.Planes[0] + 150 * 40))[0] = 0;
    RemakeDisplay();
    show("RemakeDisplay");
    s->ViewPort.RasInfo->BitMap = orig;
    MakeScreen(s); RethinkDisplay();
    show("back");
    s->RastPort.BitMap = &two;
    MakeScreen(s); RethinkDisplay();
    show("rp = two");
    s->RastPort.BitMap = orig;

    a = AllocScreenBuffer(s, NULL, SB_SCREEN_BITMAP);
    b = AllocScreenBuffer(s, NULL, SB_COPY_BITMAP);
    if (a && b) {
        who("  a", a->sb_BitMap);
        bufbm = b->sb_BitMap;
        who("b", b->sb_BitMap); probe_ch('\n');
        probe_s("  change "); probe_dec(ChangeScreenBuffer(s, b) != 0); probe_ch('\n');
        WaitTOF(); WaitTOF();
        show("ChangeScreenBuffer b");
        ChangeScreenBuffer(s, a);
        WaitTOF(); WaitTOF();
        show("ChangeScreenBuffer a");
    } else {
        probe_s("  no buffers\n");
    }
    FreeScreenBuffer(s, b);
    FreeScreenBuffer(s, a);
    CloseWindow(w);
    CloseScreen(s);
}

int main(void)
{
    static struct BitMap cust;
    int i;

    IntuitionBase = OpenLibrary("intuition.library", 39);
    GfxBase = OpenLibrary("graphics.library", 39);
    if (!IntuitionBase || !GfxBase)
        return 20;
    InitBitMap(&two, 2, W, H);
    InitBitMap(&cust, 2, W, H);
    for (i = 0; i < 2; i++) {
        two.Planes[i] = (PLANEPTR)AllocMem(40 * H, MEMF_CHIP | MEMF_CLEAR);
        cust.Planes[i] = (PLANEPTR)AllocMem(40 * H, MEMF_CHIP | MEMF_CLEAR);
        if (!two.Planes[i] || !cust.Planes[i])
            return 20;
    }
    run("plain screen", NULL);
    run("CUSTOMBITMAP", &cust);
    for (i = 0; i < 2; i++) {
        FreeMem(two.Planes[i], 40 * H);
        FreeMem(cust.Planes[i], 40 * H);
    }
    probe_flush();
    return 0;
}
