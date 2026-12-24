/*
 * Probe: Bobs drawn into a window's RastPort.  The Gallows (Fish 586)
 * adds Bobs to the RastPort of a GIMMEZEROZERO window with a title bar;
 * on 3.1 the Bob appears at its X/Y inside the window (through the layer),
 * and a Bob that hangs over the window's edge is clipped there.  Prints
 * screen pixels around three Bobs: inside, across the right edge, and
 * redrawn after a move with SAVEBACK.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gels.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <inline/exec.h>
#include <inline/intuition.h>
#include <inline/graphics.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;

static struct Window *win;

static WORD *chip_words(LONG n, UWORD fill)
{
    WORD *p = (WORD *)AllocMem(n * sizeof(WORD), MEMF_CHIP | MEMF_CLEAR);
    LONG i;

    for (i = 0; p && i < n; i++)
        p[i] = (WORD)fill;
    return p;
}

/* a 16x4 one-plane Bob, all pixels set, drawn in pen 1 */
static void init_bob(struct Bob *bob, struct VSprite *vs, WORD x, WORD y, WORD flags)
{
    UBYTE *p;
    LONG i;

    for (p = (UBYTE *)vs, i = 0; i < (LONG)sizeof(*vs); i++) p[i] = 0;
    for (p = (UBYTE *)bob, i = 0; i < (LONG)sizeof(*bob); i++) p[i] = 0;
    vs->X = x; vs->Y = y; vs->Height = 4; vs->Width = 1; vs->Depth = 1;
    vs->Flags = flags; vs->ImageData = chip_words(4, 0xffff);
    vs->PlanePick = 1; vs->PlaneOnOff = 0;
    vs->CollMask = chip_words(4, 0); vs->BorderLine = chip_words(1, 0);
    InitMasks(vs);
    bob->BobVSprite = vs; bob->ImageShadow = vs->CollMask;
    bob->SaveBuffer = (flags & SAVEBACK) ? chip_words(8, 0) : NULL;
    vs->VSBob = bob;
}

/* screen pens around window-inner position x,y: rows y-1..y+4, every
 * second column from x-4 to x+20 */
static void grid(const char *label, WORD x, WORD y)
{
    struct RastPort *srp = &win->WScreen->RastPort;
    WORD x0 = win->LeftEdge + win->BorderLeft + x, y0 = win->TopEdge + win->BorderTop + y, i, j;

    P_SECTION(label);
    for (j = -1; j <= 4; j++) {
        for (i = -4; i <= 20; i += 2)
            probe_ch(x0 + i >= win->WScreen->Width ? '.' : '0' + (char)ReadPixel(srp, x0 + i, y0 + j));
        probe_ch('\n');
    }
}

int main(void)
{
    struct VSprite head, tail, vs1, vs2, vs3;
    struct Bob b1, b2, b3;
    struct GelsInfo gi;
    struct RastPort *rp;
    struct ViewPort *vp;
    UBYTE *p;
    LONG i;
    WORD iw;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    win = OpenWindowTags(NULL, WA_Left, 40, WA_Top, 30, WA_Width, 200, WA_Height, 80,
                         WA_Title, (ULONG)"bobwindow",
                         WA_Flags, WFLG_ACTIVATE | WFLG_DRAGBAR | WFLG_GIMMEZEROZERO, TAG_DONE);
    if (!win)
        return 20;
    rp = win->RPort;
    vp = &win->WScreen->ViewPort;
    iw = win->Width - win->BorderLeft - win->BorderRight;
    P_LONG("BorderTop", win->BorderTop);
    P_LONG("inner width", iw);

    for (p = (UBYTE *)&gi, i = 0; i < (LONG)sizeof(gi); i++) p[i] = 0;
    InitGels(&head, &tail, &gi);
    gi.nextLine = (WORD *)AllocMem(8 * sizeof(WORD), MEMF_CLEAR);
    gi.lastColor = (WORD **)AllocMem(8 * sizeof(LONG), MEMF_CLEAR);
    gi.collHandler = (struct collTable *)AllocMem(sizeof(struct collTable), MEMF_CLEAR);
    gi.sprRsrvd = 0xFC;
    gi.leftmost = 0; gi.rightmost = iw - 1; gi.topmost = 0; gi.bottommost = 60;
    rp->GelsInfo = &gi;

    init_bob(&b1, &vs1, 20, 10, 0);
    init_bob(&b2, &vs2, iw - 8, 30, 0);            /* half outside the window */
    init_bob(&b3, &vs3, 60, 20, SAVEBACK);
    AddBob(&b1, rp);
    AddBob(&b2, rp);
    AddBob(&b3, rp);
    SortGList(rp);
    DrawGList(rp, vp);
    WaitTOF();
    grid("Bob at 20,10", 20, 10);
    grid("Bob across the right edge", iw - 8, 30);
    grid("SAVEBACK Bob at 60,20", 60, 20);
    P_LONG("ReadPixel(window rp, 20,10)", ReadPixel(rp, 20, 10));
    P_LONG("ReadPixel(window rp, 19,10)", ReadPixel(rp, 19, 10));

    vs3.X = 100; vs3.Y = 40;
    SortGList(rp);
    DrawGList(rp, vp);
    WaitTOF();
    grid("SAVEBACK Bob moved: old place", 60, 20);
    grid("SAVEBACK Bob moved: new place", 100, 40);

    RemBob(&b1); RemBob(&b2); RemBob(&b3);
    DrawGList(rp, vp);
    WaitTOF();
    grid("after RemBob: 20,10", 20, 10);
    grid("after RemBob: 100,40", 100, 40);
    rp->GelsInfo = NULL;
    CloseWindow(win);
    probe_flush();
    return 0;
}
