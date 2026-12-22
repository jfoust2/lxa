/*
 * Probe: DrawImage() with Image.Depth disagreeing with PlanePick.
 * Professional Draw 1.0 has three tool images with Depth 0 and PlanePick 1;
 * AmigaOS 3.1 draws them. Draws images with Depth 0..2 and PlanePick
 * 0..3 into a two-plane bitmap and prints the pens.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfx.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "idump.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

/* two planes of 16x2: plane 0 = 0xf0f0 / 0x0f0f, plane 1 = 0xff00 / 0x00ff */
static const UWORD src[] = { 0xf0f0, 0x0f0f, 0xff00, 0x00ff };

int main(void)
{
    struct RastPort rp;
    struct Image im;
    WORD depth, pick, onoff, x, y;
    UWORD *data;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    InitRastPort(&rp);
    rp.BitMap = AllocBitMap(32, 4, 2, BMF_CLEAR, NULL);
    /* the blitter reads image data from chip memory only */
    data = (UWORD *)AllocMem(sizeof(src), MEMF_CHIP);
    if (!rp.BitMap || !data)
        return 20;
    CopyMem((APTR)src, data, sizeof(src));

    for (onoff = 0; onoff <= 2; onoff += 2)
        for (depth = 0; depth <= 2; depth++)
            for (pick = 0; pick <= 3; pick++)
            {
                SetRast(&rp, 0);
                im.LeftEdge = 0;
                im.TopEdge = 0;
                im.Width = 16;
                im.Height = 2;
                im.Depth = depth;
                im.ImageData = data;
                im.PlanePick = pick;
                im.PlaneOnOff = onoff;
                im.NextImage = NULL;
                DrawImage(&rp, &im, 0, 0);
                probe_s("depth ");
                probe_dec(depth);
                probe_s(" pick ");
                probe_dec(pick);
                probe_s(" onoff ");
                probe_dec(onoff);
                probe_ch(':');
                for (y = 0; y < 2; y++)
                {
                    probe_ch(' ');
                    for (x = 0; x < 16; x++)
                        probe_ch((char)('0' + ReadPixel(&rp, x, y)));
                }
                probe_ch('\n');
            }
    FreeMem(data, sizeof(src));
    FreeBitMap(rp.BitMap);
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
