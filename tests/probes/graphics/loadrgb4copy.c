/*
 * Probe: LoadRGB4()/SetRGB4() through a copy of a screen's ViewPort.
 * MRBackup 2.1 (Fish 129) copies the 40 bytes of its new screen's ViewPort
 * to the stack and calls LoadRGB4() with the copy; on 3.1 the screen shows
 * the new colours (twin screenshot).  Prints the colour map and where
 * ColorMap.cm_vp points after each call.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase = NULL;
struct Library *GfxBase = NULL;

static UWORD table[8] = { 0x000, 0xfff, 0x666, 0xf00, 0x0f0, 0xb70, 0x0ff, 0xf0f };

static void show(const char *label, struct Screen *s, struct ViewPort *copy)
{
    struct ColorMap *cm = s->ViewPort.ColorMap;
    WORD i;

    P_SECTION(label);
    for (i = 0; i < 8; i++) {
        probe_hex(GetRGB4(cm, i), 4);
        probe_ch(i == 7 ? '\n' : ' ');
    }
    probe_s("cm_vp: ");
    probe_s(cm->cm_vp == &s->ViewPort ? "the screen's ViewPort\n" :
            cm->cm_vp == copy ? "the copy\n" : cm->cm_vp ? "something else\n" : "NULL\n");
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 3, 0, 1, HIRES, CUSTOMSCREEN, NULL,
                                   (UBYTE *)"loadrgb4copy", NULL, NULL };
    struct Screen *s;
    struct ViewPort copy;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 33);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 33);
    if (!IntuitionBase || !GfxBase)
        return 20;
    s = OpenScreen(&ns);
    if (!s)
        return 20;
    copy = s->ViewPort;
    show("after OpenScreen", s, &copy);
    LoadRGB4(&copy, table, 8);
    show("after LoadRGB4(copy)", s, &copy);
    SetRGB4(&copy, 1, 1, 2, 3);
    show("after SetRGB4(copy)", s, &copy);
    SetRGB32(&copy, 2, 0x11111111, 0x88888888, 0xffffffff);
    show("after SetRGB32(copy)", s, &copy);
    SetRGB4(&s->ViewPort, 3, 4, 5, 6);
    show("after SetRGB4(screen)", s, &copy);
    WaitTOF(); WaitTOF();
    CloseScreen(s);
    probe_flush();
    return 0;
}
