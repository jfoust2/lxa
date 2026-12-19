/*
 * viewmodes ehb|ham|late - 64 columns with all pens of a six plane screen
 *
 * "late" opens a plain screen and sets HAM in its ViewPort afterwards, as many
 * old programs do. Only V33 calls are used: the source, built with
 * -mcrt=nix13, also runs on a real 1.3.
 */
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

static UWORD colors[32] =
{
    0x000, 0xfff, 0xf00, 0x0f0, 0x00f, 0xff0, 0x0ff, 0xf0f,
    0x123, 0x456, 0x789, 0xabc, 0xdef, 0x321, 0x654, 0x987,
    0x111, 0x222, 0x333, 0x444, 0x555, 0x666, 0x777, 0x888,
    0x9a0, 0xb0c, 0x0de, 0xf73, 0x37f, 0x7f3, 0xc84, 0x48c
};

int main(int argc, char **argv)
{
    static struct NewScreen ns = { 0, 0, 320, 200, 6, 0, 1, 0, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    char mode = argc > 1 ? argv[1][0] : 'e';
    struct Screen *s;
    int i;

    GfxBase = (struct GfxBase *)OpenLibrary((CONST_STRPTR)"graphics.library", 33);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 33);
    if (!GfxBase || !IntuitionBase)
        return 20;

    ns.ViewModes = mode == 'e' ? EXTRA_HALFBRITE : mode == 'h' ? HAM : 0;
    s = OpenScreen(&ns);
    if (!s)
        return 20;
    if (mode == 'l')
    {
        s->ViewPort.Modes |= HAM;
        MakeScreen(s);
        RethinkDisplay();
    }
    LoadRGB4(&s->ViewPort, colors, 32);
    ShowTitle(s, FALSE);
    for (i = 0; i < 64; i++)
    {
        SetAPen(&s->RastPort, mode == 'e' ? i : (i * 37 + 1) & 63);
        RectFill(&s->RastPort, i * 5, 0, i * 5 + 4, 199);
    }
    Write(Output(), (CONST APTR)"READY\n", 6);
    ScreenToFront(s);   /* the first output may have opened a console window */
    Delay(50 * 60);
    CloseScreen(s);
    CloseLibrary((struct Library *)IntuitionBase);
    CloseLibrary((struct Library *)GfxBase);
    return 0;
}
