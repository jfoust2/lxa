/*
 * Probe: boolean gadgets with GFLG_SELECTED and GADGHCOMP highlighting
 * when the window opens and after RefreshGList(). Professional Draw's tool
 * box opens with its current tool selected; AmigaOS 3.1 shows it
 * complemented.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfx.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "idump.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static const UWORD src[] = { 0xff00, 0xff00, 0x0000, 0x0000 };
static SHORT xy[] = { 0, 0, 15, 0, 15, 3, 0, 3, 0, 0 };
static struct Border border = { 0, 0, 1, 0, JAM1, 5, xy, NULL };

static void row(struct RastPort *rp, const char *name, WORD x, WORD y)
{
    WORD i, j;

    probe_s(name);
    for (j = 0; j < 4; j++)
    {
        probe_ch(' ');
        for (i = 0; i < 16; i++)
            probe_ch((char)('0' + ReadPixel(rp, x + i, y + j)));
    }
    probe_ch('\n');
}

static void dump(struct Window *w, const char *when)
{
    struct RastPort *rp = w->RPort;

    P_SECTION(when);
    row(rp, "image selected  ", 20, 20);
    row(rp, "image normal    ", 40, 20);
    row(rp, "border selected ", 20, 30);
    row(rp, "border normal   ", 40, 30);
}

int main(void)
{
    struct Image im = { 0, 0, 16, 4, 1, NULL, 1, 0, NULL };
    struct Gadget g[4];
    struct Window *w;
    UWORD *data;
    int i;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    data = (UWORD *)AllocMem(sizeof(src), MEMF_CHIP);
    if (!data)
        return 20;
    CopyMem((APTR)src, data, sizeof(src));
    im.ImageData = data;

    for (i = 0; i < 4; i++)
    {
        struct Gadget *gd = &g[i];
        gd->NextGadget = i < 3 ? &g[i + 1] : NULL;
        gd->LeftEdge = (i & 1) ? 40 : 20;
        gd->TopEdge = (i < 2) ? 20 : 30;
        gd->Width = 16;
        gd->Height = 4;
        gd->Flags = GFLG_GADGHCOMP | ((i < 2) ? GFLG_GADGIMAGE : 0) | ((i & 1) ? 0 : GFLG_SELECTED);
        gd->Activation = GACT_RELVERIFY | GACT_TOGGLESELECT;
        gd->GadgetType = GTYP_BOOLGADGET;
        gd->GadgetRender = (i < 2) ? (APTR)&im : (APTR)&border;
        gd->SelectRender = NULL;
        gd->GadgetText = NULL;
        gd->MutualExclude = 0;
        gd->SpecialInfo = NULL;
        gd->GadgetID = i;
        gd->UserData = NULL;
    }

    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 100, WA_Height, 50,
                       WA_Flags, WFLG_BORDERLESS, WA_Gadgets, (ULONG)g, TAG_END);
    if (!w)
        return 20;
    Delay(10);
    dump(w, "after OpenWindow");
    RefreshGList(g, w, NULL, -1);
    Delay(10);
    dump(w, "after RefreshGList");
    CloseWindow(w);
    FreeMem(data, sizeof(src));
    CloseLibrary(GfxBase);
    CloseLibrary(IntuitionBase);
    return 0;
}
