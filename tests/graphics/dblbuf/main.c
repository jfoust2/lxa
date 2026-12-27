/*
 * Which bitmap of a screen is on the display while a program swaps them.
 * The driver (graphics_gtest DoubleBuffer*) compares pixels with AmigaOS
 * 3.1's display.  Argument: the case.  Prints READY and waits.
 *   a  RasInfo->BitMap = second bitmap, MakeScreen(), RethinkDisplay(),
 *      then drawing with the screen's RastPort (the first bitmap)
 *   b  the same and back again
 *   n  RasInfo->BitMap changed, nothing called
 *   s  ChangeScreenBuffer(), then drawing with the screen's RastPort
 *   r  ViewPort.ColorMap replaced, RemakeDisplay()
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/gfx.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include <stdio.h>

struct IntuitionBase *IntuitionBase;
struct GfxBase *GfxBase;

int main(int argc, char **argv)
{
    static struct NewScreen ns = { 0, 0, 320, 200, 2, 0, 1, 0, CUSTOMSCREEN | SCREENQUIET, NULL, NULL, NULL, NULL };
    static UWORD pal[4] = { 0x444, 0xfff, 0xf80, 0x08f }, pal2[4] = { 0x123, 0xff0, 0x0f0, 0xf0f };
    static struct BitMap two;
    static struct RastPort rp2;
    char m = argc > 1 ? argv[1][0] : 'a';
    struct Screen *s;
    struct BitMap *orig;
    WORD i;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 39);
    if (!IntuitionBase || !GfxBase || !(s = OpenScreen(&ns)))
        return 20;
    LoadRGB4(&s->ViewPort, pal, 4);
    InitBitMap(&two, 2, 320, 200);
    for (i = 0; i < 2; i++)
        if (!(two.Planes[i] = (PLANEPTR)AllocMem(8000, MEMF_CHIP | MEMF_CLEAR)))
            return 20;
    InitRastPort(&rp2);
    rp2.BitMap = &two;
    orig = s->ViewPort.RasInfo->BitMap;
    SetAPen(&s->RastPort, 1);
    RectFill(&s->RastPort, 40, 40, 79, 79);
    SetAPen(&rp2, 2);
    RectFill(&rp2, 120, 40, 159, 79);

    if (m == 'a' || m == 'b') {
        s->ViewPort.RasInfo->BitMap = &two;
        MakeScreen(s);
        RethinkDisplay();
        SetAPen(&s->RastPort, 3);
        RectFill(&s->RastPort, 200, 40, 239, 79);
        if (m == 'b') {
            s->ViewPort.RasInfo->BitMap = orig;
            MakeScreen(s);
            RethinkDisplay();
        }
    } else if (m == 'n') {
        s->ViewPort.RasInfo->BitMap = &two;
        WaitTOF();
        WaitTOF();
    } else if (m == 's') {
        struct ScreenBuffer *b = AllocScreenBuffer(s, NULL, SB_COPY_BITMAP);
        if (!b || !ChangeScreenBuffer(s, b))
            return 21;
        WaitTOF();
        SetAPen(&s->RastPort, 3);
        RectFill(&s->RastPort, 200, 40, 239, 79);
    } else if (m == 'r') {
        struct ColorMap *cm = GetColorMap(32);
        for (i = 0; i < 4; i++)
            SetRGB4CM(cm, i, pal2[i] >> 8, (pal2[i] >> 4) & 15, pal2[i] & 15);
        s->ViewPort.ColorMap = cm;
        RemakeDisplay();
    }
    printf("READY\n");
    fflush(stdout);
    Wait(SIGBREAKF_CTRL_C);
    return 0;
}
