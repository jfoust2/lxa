/*
 * Probe: OpenScreen with CUSTOMBITMAP (NewScreen.CustomBitMap) and
 * OpenScreenTags with SA_BitMap.  Which bitmap the screen's RastPort and
 * ViewPort use, whether the screen's own BitMap copies the program's planes,
 * whether Intuition clears the program's bitmap or draws its title bar into
 * it, and where screen rendering and direct plane writes end up.
 * (VistaPro draws its map straight into the planes of its custom bitmap.)
 */
#include <exec/memory.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

#define W 640
#define H 200
#define D 3

static LONG count_set(PLANEPTR p, LONG from_row, LONG rows)
{
    LONG n = 0, i;
    UBYTE *b = (UBYTE *)p + from_row * (W / 8);
    for (i = 0; i < rows * (W / 8); i++)
        if (b[i]) n++;
    return n;
}

static void check(struct Screen *s, struct BitMap *bm)
{
    int i;
    BOOL same = TRUE;

    if (!s) { probe_s("screen = NULL\n"); return; }
    for (i = 0; i < D; i++)
        if (s->BitMap.Planes[i] != bm->Planes[i]) same = FALSE;
    P_BOOL("Screen.BitMap planes are the program's", same);
    P_LONG("Screen.BitMap.Depth", s->BitMap.Depth);
    P_LONG("Screen.BitMap.BytesPerRow", s->BitMap.BytesPerRow);
    P_LONG("Screen.BitMap.Rows", s->BitMap.Rows);
    P_BOOL("RastPort.BitMap == program's bitmap", s->RastPort.BitMap == bm);
    P_BOOL("RastPort.BitMap == &Screen.BitMap", s->RastPort.BitMap == &s->BitMap);
    P_BOOL("RasInfo->BitMap == program's bitmap", s->ViewPort.RasInfo && s->ViewPort.RasInfo->BitMap == bm);
    P_BOOL("RasInfo->BitMap == &Screen.BitMap", s->ViewPort.RasInfo && s->ViewPort.RasInfo->BitMap == &s->BitMap);
    P_BOOL("Flags has CUSTOMBITMAP", (s->Flags & CUSTOMBITMAP) != 0);
    /* the body was filled with 0xFF before OpenScreen */
    P_LONG("plane 0 body bytes still set (of 8000)", count_set(bm->Planes[0], 100, 100));
    P_LONG("plane 1 body bytes still set (of 8000)", count_set(bm->Planes[1], 100, 100));
    P_LONG("plane 0 title rows bytes set", count_set(bm->Planes[0], 0, s->BarHeight + 1));
    P_LONG("plane 1 title rows bytes set", count_set(bm->Planes[1], 0, s->BarHeight + 1));

    /* screen rendering lands in the program's planes */
    SetAPen(&s->RastPort, 5);
    RectFill(&s->RastPort, 0, 150, 15, 150);
    P_HEX("plane 0 row 150 after RectFill pen 5", ((UWORD *)(bm->Planes[0] + 150 * (W / 8)))[0]);
    P_HEX("plane 1 row 150 after RectFill pen 5", ((UWORD *)(bm->Planes[1] + 150 * (W / 8)))[0]);
    P_HEX("plane 2 row 150 after RectFill pen 5", ((UWORD *)(bm->Planes[2] + 150 * (W / 8)))[0]);
    /* a direct plane write is seen by ReadPixel through the screen */
    ((UBYTE *)bm->Planes[2])[160 * (W / 8)] = 0x80;
    ((UBYTE *)bm->Planes[0])[160 * (W / 8)] = 0x00;
    ((UBYTE *)bm->Planes[1])[160 * (W / 8)] = 0x00;
    P_LONG("ReadPixel(0,160) after direct write of pen 4", ReadPixel(&s->RastPort, 0, 160));
}

static void fill(struct BitMap *bm)
{
    int i;
    for (i = 0; i < D; i++)
    {
        UBYTE *p = (UBYTE *)bm->Planes[i];
        LONG j;
        for (j = 0; j < (W / 8) * H; j++) p[j] = (j >= 100 * (W / 8) && j < 200 * (W / 8)) ? 0xFF : 0x00;
    }
}

int main(void)
{
    struct BitMap bm;
    struct NewScreen ns = { 0, 0, W, H, D, 0, 1, HIRES, CUSTOMSCREEN | CUSTOMBITMAP, NULL,
                            (UBYTE *)"Custom", NULL, NULL };
    struct Screen *s;
    int i;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase) return 20;

    InitBitMap(&bm, D, W, H);
    for (i = 0; i < D; i++)
        if (!(bm.Planes[i] = AllocRaster(W, H))) return 20;

    P_SECTION("NewScreen CUSTOMBITMAP");
    fill(&bm);
    ns.CustomBitMap = &bm;
    s = OpenScreen(&ns);
    check(s, &bm);
    if (s) CloseScreen(s);

    P_SECTION("OpenScreenTags SA_BitMap");
    fill(&bm);
    s = OpenScreenTags(NULL, SA_Width, W, SA_Height, H, SA_Depth, D, SA_DisplayID, HIRES_KEY,
                       SA_BitMap, (ULONG)&bm, SA_Title, (ULONG)"Tags", TAG_DONE);
    check(s, &bm);
    if (s) CloseScreen(s);

    P_SECTION("after CloseScreen");
    P_LONG("plane 1 body bytes still set", count_set(bm.Planes[1], 100, 100));

    for (i = 0; i < D; i++) FreeRaster(bm.Planes[i], W, H);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
