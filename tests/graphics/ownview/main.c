/*
 * Test program for LoadView(): a View of the program's own (graphics_gtest
 * OwnView*).  Argument: which one.  The expected pictures are those of
 * AmigaOS 3.1 on an A4000.  Prints READY when the picture is complete and
 * waits.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <graphics/view.h>
#include <graphics/gfxmacros.h>
#include <graphics/copper.h>
#include <hardware/custom.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include <stdlib.h>

struct GfxBase *GfxBase;
static struct View v;
static struct ViewPort vp[2];
static struct RasInfo ri[2];
static struct BitMap bm[2];
static struct RastPort rp;
static UWORD cols[4] = { 0x005, 0xf00, 0x0f0, 0xff0 }, cols2[4] = { 0x500, 0x0ff, 0xf0f, 0xfff };

static void make(int n, int w, int h, int d, int dw, int dh, int dx, int dy, UWORD modes, UWORD *c)
{
    int i;

    InitVPort(&vp[n]);
    InitBitMap(&bm[n], d, w, h);
    for (i = 0; i < d; i++)
    {
        bm[n].Planes[i] = AllocRaster(w, h);
        BltClear(bm[n].Planes[i], RASSIZE(w, h), 1);
    }
    ri[n].BitMap = &bm[n];
    vp[n].DWidth = dw;
    vp[n].DHeight = dh;
    vp[n].DxOffset = dx;
    vp[n].DyOffset = dy;
    vp[n].Modes = modes;
    vp[n].RasInfo = &ri[n];
    vp[n].ColorMap = GetColorMap(4);
    LoadRGB4(&vp[n], c, 4);
    InitRastPort(&rp);
    rp.BitMap = &bm[n];
    SetAPen(&rp, 1);
    RectFill(&rp, 0, 0, w - 1, 0);
    RectFill(&rp, 0, h - 1, w - 1, h - 1);
    RectFill(&rp, 0, 0, 0, h - 1);
    RectFill(&rp, w - 1, 0, w - 1, h - 1);
    SetAPen(&rp, 2);
    for (i = 0; i < w; i += 16)
    {
        Move(&rp, i, 2);
        Draw(&rp, i, 20 + (i & 63));
    }
    SetAPen(&rp, 3);
    Move(&rp, 20, 60);
    Text(&rp, (STRPTR)"Own View", 8);
    Move(&rp, 0, 0);
    Draw(&rp, w - 1, h - 1);
}

/* 6: 32 colours, 7: 256 colours, 8: HAM, 9: two playfields, 10: user copper list */
static void make_colours(int m)
{
    static UWORD big[256];
    int i, d = m == 6 ? 5 : m == 7 ? 8 : m == 8 ? 6 : m == 9 ? 2 : 3;
    int n = m == 7 ? 256 : m == 6 ? 32 : 16;

    for (i = 0; i < 256; i++)
        big[i] = (i * 0x137 + 0x24) & 0xfff;
    make(0, 320, 200, d, 320, 200, 0, 0, m == 8 ? HAM : m == 9 ? DUALPF : 0, cols);
    vp[0].ColorMap = GetColorMap(n);
    LoadRGB4(&vp[0], big, n);
    rp.BitMap = &bm[0];
    if (m != 9)
        for (i = 0; i < (1 << d); i++)
        {
            SetAPen(&rp, i);
            RectFill(&rp, (i % 32) * 10, 90 + (i / 32) * 10, (i % 32) * 10 + 9, 99 + (i / 32) * 10);
        }
    if (m == 9)
    {
        make(1, 320, 200, 2, 320, 200, 0, 0, 0, cols);
        rp.BitMap = &bm[1];
        SetRast(&rp, 0);
        SetAPen(&rp, 2);
        RectFill(&rp, 100, 50, 200, 150);
        ri[0].Next = &ri[1];
        ri[1].RxOffset = 5;
    }
    if (m == 10)
    {
        struct UCopList *u = AllocMem(sizeof(*u), MEMF_PUBLIC | MEMF_CLEAR);

        CINIT(u, 40);
        for (i = 0; i < 10; i++)
        {
            CWAIT(u, i * 18 + 4, 0);
            CMOVE(u, ((struct Custom *)0xdff000)->color[0], i * 0x111);
        }
        CEND(u);
        vp[0].UCopIns = u;
    }
}

int main(int argc, char **argv)
{
    int m = argc > 1 ? atoi(argv[1]) : 0;
    struct View *old;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 0);
    old = GfxBase->ActiView;
    InitView(&v);
    v.ViewPort = &vp[0];
    switch (m)
    {
        case 0: make(0, 320, 200, 2, 320, 200, 0, 0, 0, cols); break;
        case 1: make(0, 640, 200, 2, 640, 200, 0, 0, HIRES, cols); break;
        case 2:                 /* part of a larger bitmap, scrolled later */
            make(0, 400, 300, 2, 320, 200, 0, 0, 0, cols);
            ri[0].RxOffset = 21;
            ri[0].RyOffset = 9;
            break;
        case 3:                 /* a lores and a hires ViewPort */
            make(0, 320, 90, 2, 320, 90, 0, 0, 0, cols);
            make(1, 640, 100, 2, 640, 100, 0, 95, HIRES, cols2);
            vp[0].Next = &vp[1];
            break;
        case 4: make(0, 320, 400, 2, 320, 400, 0, 0, LACE, cols); break;
        case 5: make(0, 300, 150, 2, 300, 150, 11, 20, 0, cols); break;
        default: make_colours(m); break;
    }
    MakeVPort(&v, &vp[0]);
    if (m == 3)
        MakeVPort(&v, &vp[1]);
    if (m == 4)
        v.Modes |= LACE;
    MrgCop(&v);
    LoadView(&v);
    WaitTOF();
    if (m == 2)
    {
        ri[0].RxOffset = 40;
        ScrollVPort(&vp[0]);
        SetRGB4(&vp[0], 0, 0, 5, 5);
    }
    WaitTOF();
    Write(Output(), (APTR)"READY\n", 6);
    Delay(1000);
    LoadView(old);
    return 0;
}
