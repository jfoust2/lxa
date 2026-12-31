/* screenfront - a red and a blue screen change places, one second per step */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <graphics/gfxbase.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/graphics.h>
#include <inline/intuition.h>

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;
struct GfxBase *GfxBase = NULL;
struct IntuitionBase *IntuitionBase = NULL;

static struct Screen *open_screen(int r, int b)
{
    static struct NewScreen ns = { 0, 0, 320, 200, 2, 0, 1, 0, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    struct Screen *s = OpenScreen(&ns);

    if (s)
    {
        /* not SetRGB4(): GCC's stub loads only the low byte of a gun, and
         * 3.1 uses the bits above it (probe graphics/rgb4range) */
        UWORD color = (UWORD)((r << 8) | b);

        LoadRGB4(&s->ViewPort, &color, 1);
    }
    return s;
}

static void step(const char *name, int len)
{
    Write(Output(), (CONST APTR)name, len);
    Delay(50);
}

int main(void)
{
    struct Screen *red, *blue;

    GfxBase = (struct GfxBase *)OpenLibrary((CONST_STRPTR)"graphics.library", 33);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 33);
    if (!GfxBase || !IntuitionBase)
        return 20;
    red = open_screen(15, 0);
    blue = open_screen(0, 15);
    if (!red || !blue)
        return 20;
    step("open\n", 5);
    ScreenToBack(blue);
    step("back\n", 5);
    ScreenToFront(blue);
    step("front\n", 6);
    CloseScreen(blue);
    step("close\n", 6);
    CloseScreen(red);
    CloseLibrary((struct Library *)IntuitionBase);
    CloseLibrary((struct Library *)GfxBase);
    return 0;
}
