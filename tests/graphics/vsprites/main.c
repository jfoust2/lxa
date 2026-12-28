/*
 * Test program for VSprites shown by hardware sprites (graphics_gtest
 * VSprites*).  Argument: which case.  The expected pictures are those of
 * AmigaOS 3.1 on an A4000.  Prints READY and waits.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfxbase.h>
#include <graphics/gels.h>
#include <graphics/collide.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include <clib/dos_protos.h>

struct GfxBase *GfxBase;
struct IntuitionBase *IntuitionBase;
static struct GelsInfo gi;
static struct VSprite head, tail, vs[32];
static WORD nextline[8], *lastcolor[8], cols[12][3];
static struct collTable ct;

int main(int argc, char **argv)
{
    char m = argc > 1 ? argv[1][0] : 'a';
    int i, n = 2, h = 12;
    UWORD *img;
    struct Screen *s;
    struct NewScreen ns = { 0, 0, 320, 200, 2, 0, 1, 0, CUSTOMSCREEN | SCREENQUIET, NULL, (UBYTE *)"x", NULL, NULL };

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 0);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 0);
    if (m == 'b') { ns.Width = 640; ns.ViewModes = HIRES; }
    if (m == 'e') { ns.Height = 400; ns.ViewModes = LACE; }
    s = OpenScreen(&ns);
    for (i = 0; i < 4; i++)
        SetRGB4(&s->ViewPort, i, i * 5, i * 3, 8);
    SetAPen(&s->RastPort, 1);
    for (i = 0; i < ns.Width; i += 20)
        RectFill(&s->RastPort, i, 0, i, 199);
    img = AllocMem(256, MEMF_CHIP);
    for (i = 0; i < h; i++)
    {
        img[i * 2] = (i == 0 || i == h - 1) ? 0xffff : 0xf00f;
        img[i * 2 + 1] = 0x0ff0 | (i < 4 ? 0x8000 : 0);
    }
    for (i = 0; i < 12; i++)
    {
        cols[i][0] = 0xf00 + i * 0x013;
        cols[i][1] = 0x0f0 + i * 0x101;
        cols[i][2] = 0x00f + i * 0x110;
    }
    gi.sprRsrvd = (BYTE)(m == 'h' ? 0xff : m == 'j' ? 0x04 : m == 'k' ? 0x0c : 0xfc);
    gi.nextLine = nextline;
    gi.lastColor = lastcolor;
    gi.collHandler = &ct;
    InitGels(&head, &tail, &gi);
    s->RastPort.GelsInfo = &gi;
    switch (m)
    {
        case 'c': case 'd': case 'h': case 'k': n = 10; break;
        case 'f': n = 30; break;
        case 'j': n = 8; break;
        case 'g': n = 4; break;
    }
    for (i = 0; i < n; i++)
    {
        vs[i].Flags = VSPRITE;
        vs[i].Height = h;
        vs[i].Width = 1;
        vs[i].Depth = 2;
        vs[i].ImageData = (WORD *)img;
        vs[i].SprColors = cols[(m == 'd' || m == 'h') ? 0 : m == 'f' ? i % 6 : i % 12];
        vs[i].X = 20 + i * 25;
        vs[i].Y = 30 + ((m == 'a' || m == 'b' || m == 'e') ? i * 5 : 0);
        if (m == 'f') { vs[i].X = 20 + (i % 6) * 40; vs[i].Y = 20 + (i / 6) * (h + (i / 6)); }
        if (m == 'j') { vs[i].X = 40 + i * 10; vs[i].Y = 20 + i * (h + i - 2); }
        if (m == 'g') { vs[i].X = 50 + i * 6; vs[i].Y = 50 + i * 3; }
        if (m == 'l') { vs[i].X = i ? 310 : -8; vs[i].Y = i ? -5 : 195; }
        AddVSprite(&vs[i], &s->RastPort);
    }
    SortGList(&s->RastPort);
    DrawGList(&s->RastPort, &s->ViewPort);
    if (m != 'i')               /* i: not shown until the display is remade */
    {
        MakeScreen(s);
        RethinkDisplay();
    }
    WaitTOF();
    Write(Output(), (APTR)"READY\n", 6);
    Delay(1000);
    CloseScreen(s);
    return 0;
}
