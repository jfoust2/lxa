/*
 * Probe: DrawBevelBoxA(), a frameiclass image and a system image drawn into
 * a RastPort in which the program left an area pattern, COMPLEMENT or
 * INVERSVID, a line pattern or a Mask (Fish 812 PPMC: its frames were
 * dotted on lxa) - and what the calls leave in the RastPort.
 */
#include <intuition/intuition.h>
#include <intuition/imageclass.h>
#include <libraries/gadtools.h>
#include <graphics/gfxmacros.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/gadtools_protos.h>
#include "probe.h"

struct Library *IntuitionBase, *GfxBase, *GadToolsBase;
static struct RastPort rp;
static UWORD dots[2] = { 0x5555, 0xaaaa };

static void dump(void)
{
    WORD x, y;
    for (y = 0; y < 8; y++) {
        probe_s("    ");
        for (x = 0; x < 28; x++) probe_ch('0' + ReadPixel(&rp, x, y));
        probe_ch('\n');
    }
    probe_s("    fg "); probe_dec((UBYTE)rp.FgPen); probe_s(" bg "); probe_dec((UBYTE)rp.BgPen);
    probe_s(" dm "); probe_dec((UBYTE)rp.DrawMode); probe_s(" mask "); probe_hex((UBYTE)rp.Mask, 2);
    probe_s(" ptrn "); probe_dec(rp.AreaPtrn != NULL); probe_ch(','); probe_dec(rp.AreaPtSz);
    probe_s(" line "); probe_hex(rp.LinePtrn, 4); probe_ch('\n');
}

int main(void)
{
    static const char *const names[] = { "plain", "pattern", "COMPLEMENT", "JAM2|INVERSVID", "line pattern", "mask 1", "pattern JAM1" };
    struct BitMap *bm;
    struct Screen *s;
    struct DrawInfo *dri;
    APTR vi, frame, sys;
    WORD c, k;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    GadToolsBase = OpenLibrary((STRPTR)"gadtools.library", 37);
    s = LockPubScreen(NULL); dri = GetScreenDrawInfo(s); vi = GetVisualInfoA(s, NULL);
    bm = AllocBitMap(64, 16, 2, BMF_CLEAR, NULL);
    frame = NewObject(NULL, (STRPTR)"frameiclass", IA_Width, 24, IA_Height, 7, IA_EdgesOnly, TRUE, IA_FrameType, FRAME_BUTTON, TAG_END);
    sys = NewObject(NULL, (STRPTR)"sysiclass", SYSIA_Which, CHECKIMAGE, SYSIA_DrawInfo, dri, TAG_END);
    for (k = 0; k < 3; k++) {
        P_SECTION(k == 0 ? "DrawBevelBoxA" : k == 1 ? "frameiclass" : "sysiclass CHECKIMAGE");
        for (c = 0; c < 7; c++) {
            InitRastPort(&rp); rp.BitMap = bm; SetRast(&rp, 0);
            SetAPen(&rp, 3); SetBPen(&rp, 1);
            if (c == 1 || c == 6) SetAfPt(&rp, dots, 1);
            if (c == 6) SetDrMd(&rp, JAM1);
            if (c == 2) SetDrMd(&rp, COMPLEMENT);
            if (c == 3) SetDrMd(&rp, JAM2 | INVERSVID);
            if (c == 4) SetDrPt(&rp, 0x3333);
            if (c == 5) SetWrMsk(&rp, 1);
            probe_s("  "); probe_s(names[c]); probe_ch('\n');
            if (k == 0) DrawBevelBox(&rp, 1, 0, 24, 7, GT_VisualInfo, vi, TAG_END);
            else DrawImageState(&rp, k == 1 ? frame : sys, 1, 0, IDS_NORMAL, dri);
            WaitBlit();
            dump();
        }
    }
    DisposeObject(sys); DisposeObject(frame); FreeBitMap(bm); FreeVisualInfo(vi); FreeScreenDrawInfo(s, dri); UnlockPubScreen(NULL, s);
    CloseLibrary(GadToolsBase); CloseLibrary(GfxBase); CloseLibrary(IntuitionBase);
    return 0;
}
