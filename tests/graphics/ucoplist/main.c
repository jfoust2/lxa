/*
 * ucoplist l|h|i|o|r|n|f - a user copper list that changes colours on the way
 * down a screen: lores, hires, interlaced, waits out of order, new base
 * colours afterwards, no RethinkDisplay() (nothing may show), freed again.
 * graphics_gtest compares the display with AmigaOS 3.1's.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfxmacros.h>
#include <graphics/gfxbase.h>
#include <intuition/intuitionbase.h>
#include <graphics/copper.h>
#include <hardware/custom.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#define CC ((struct Custom *)0xdff000)
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/graphics.h>
#include <inline/intuition.h>

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;
struct GfxBase *GfxBase = NULL;
struct IntuitionBase *IntuitionBase = NULL;

int main(int argc, char **argv)
{
    static struct NewScreen ns = { 0, 0, 320, 200, 2, 0, 1, 0, CUSTOMSCREEN, NULL, (UBYTE *)"copper", NULL, NULL };
    char m = argc > 1 ? argv[1][0] : 'l';
    struct Screen *s; struct UCopList *u; WORD x;
    static UWORD pal[4] = { 0x444, 0xfff, 0xf80, 0x08f };
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    if (m == 'h' || m == 'i') { ns.Width = 640; ns.ViewModes = HIRES; }
    if (m == 'i') { ns.Height = 400; ns.ViewModes = HIRES | LACE; }
    s = OpenScreen(&ns); if (!s) return 20;
    LoadRGB4(&s->ViewPort, pal, 4);
    for (x = 0; x < 4; x++) { SetAPen(&s->RastPort, x); RectFill(&s->RastPort, x * ns.Width / 8, 20, (x + 1) * ns.Width / 8 - 1, ns.Height - 1); }
    u = AllocMem(sizeof(*u), MEMF_PUBLIC | MEMF_CLEAR);
    CINIT(u, 40);
    if (m == 'o') {     /* order and odd positions */
        CWAIT(u, 0, 0); CMOVE(u, CC->color[3], 0x0f0);
        CWAIT(u, 60, 0); CMOVE(u, CC->color[0], 0xf00);
        CWAIT(u, 40, 0); CMOVE(u, CC->color[0], 0x0f0);     /* backwards */
        CWAIT(u, 100, 0); CMOVE(u, CC->color[2], 0x00f); CMOVE(u, CC->color[1], 0x0ff);
        CWAIT(u, 199, 0); CMOVE(u, CC->color[0], 0xff0);
        CWAIT(u, 205, 0); CMOVE(u, CC->color[0], 0xf0f);
    } else {
        CWAIT(u, 30, 0); CMOVE(u, CC->color[0], 0xf00);
        CWAIT(u, 50, 0); CMOVE(u, CC->color[0], 0x0f0); CMOVE(u, CC->color[1], 0x123);
        CWAIT(u, 80, 100); CMOVE(u, CC->color[0], 0x00f);
        CWAIT(u, 81, 160); CMOVE(u, CC->color[0], 0xff0);
        CWAIT(u, 120, 300); CMOVE(u, CC->color[2], 0x0ff);
        CWAIT(u, 150, 0); CMOVE(u, CC->color[0], 0x444);
    }
    CEND(u);
    Forbid(); s->ViewPort.UCopIns = u; Permit();
    if (m != 'n') RethinkDisplay();
    if (m == 'r') { Delay(25); LoadRGB4(&s->ViewPort, pal, 4); SetRGB4(&s->ViewPort, 0, 7, 7, 7); }
    if (m == 'f') { Delay(25); FreeVPortCopLists(&s->ViewPort); RemakeDisplay(); }
    Write(Output(), (APTR)"READY\n", 6);
    Delay(50 * 60);
    return 0;
}
