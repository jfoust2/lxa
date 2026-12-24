/*
 * Probe: does the state a program left in its window's RastPort change how
 * Intuition draws gadgets?  SOUNDEffect 1.30 (Fish 793) calls SetOPen() on
 * its window's RastPort and then RefreshGList(): on 3.1 its string and
 * proportional gadgets have no outlines.  For each RastPort state the probe
 * refreshes four gadgets and prints how many pixels of each pen their boxes
 * hold, then what the RastPort holds afterwards.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfxmacros.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct Window *win;

static UBYTE sbuf[40] = "string", sundo[40];
static struct StringInfo sinfo = { sbuf, sundo, 0, 40 };
static WORD sxy[] = { -1, -1, 100, -1, 100, 8, -1, 8, -1, -1 };
static struct Border sborder = { 0, 0, 1, 0, JAM1, 5, sxy, NULL };
static struct Gadget gstr = { NULL, 20, 20, 100, 8, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_STRGADGET,
                              (APTR)&sborder, NULL, NULL, 0, (APTR)&sinfo, 1, NULL };

static struct Image knob1, knob2;
static struct PropInfo pinfo1 = { AUTOKNOB | FREEHORIZ, 0x4000, 0, 0x4000, 0xFFFF };
static struct Gadget gprop1 = { NULL, 20, 40, 100, 10, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_PROPGADGET,
                                (APTR)&knob1, NULL, NULL, 0, (APTR)&pinfo1, 2, NULL };
static struct PropInfo pinfo2 = { AUTOKNOB | FREEHORIZ | PROPNEWLOOK, 0x4000, 0, 0x4000, 0xFFFF };
static struct Gadget gprop2 = { NULL, 20, 60, 100, 10, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_PROPGADGET,
                                (APTR)&knob2, NULL, NULL, 0, (APTR)&pinfo2, 3, NULL };

static WORD bxy[] = { 0, 0, 59, 0, 59, 11, 0, 11, 0, 0 };
static struct Border bborder = { 0, 0, 1, 0, JAM1, 5, bxy, NULL };
static struct IntuiText btext = { 1, 0, JAM1, 6, 2, NULL, (UBYTE *)"Button", NULL };
static struct Gadget gbool = { NULL, 140, 20, 60, 12, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_BOOLGADGET,
                               (APTR)&bborder, NULL, &btext, 0, NULL, 4, NULL };

static UWORD idata[] = { 0xFFFF, 0x8001, 0xBFFD, 0xA005, 0xA005, 0xBFFD, 0x8001, 0xFFFF };
static struct Image img = { 0, 0, 16, 8, 1, idata, 1, 0, NULL };
static struct Gadget gimg = { NULL, 140, 40, 16, 8, GFLG_GADGHCOMP | GFLG_GADGIMAGE, GACT_RELVERIFY,
                              GTYP_BOOLGADGET, (APTR)&img, NULL, NULL, 0, NULL, 5, NULL };

static void census(const char *name, WORD x0, WORD y0, WORD w, WORD h)
{
    LONG n[4] = { 0, 0, 0, 0 };
    WORD x, y;

    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
            n[ReadPixel(win->RPort, x0 + x, y0 + y) & 3]++;
    probe_s(name);
    probe_s(": "); probe_dec(n[0]); probe_ch(' '); probe_dec(n[1]); probe_ch(' ');
    probe_dec(n[2]); probe_ch(' '); probe_dec(n[3]); probe_ch('\n');
}

static UWORD chip_ptrn[2] = { 0xCCCC, 0x3333 };

static void rpstate(void)
{
    struct RastPort *rp = win->RPort;

    probe_s("after: FgPen "); probe_dec(rp->FgPen);
    probe_s(" BgPen "); probe_dec(rp->BgPen);
    probe_s(" AOlPen "); probe_dec(rp->AOlPen);
    probe_s(" DrawMode "); probe_dec(rp->DrawMode);
    probe_s(" outline "); probe_dec((rp->Flags & AREAOUTLINE) ? 1 : 0);
    probe_s(" AreaPtrn "); probe_s(rp->AreaPtrn ? "set" : "NULL");
    probe_s(" AreaPtSz "); probe_dec(rp->AreaPtSz);
    probe_s(" LinePtrn "); probe_hex(rp->LinePtrn, 4);
    probe_s(" Mask "); probe_hex(rp->Mask, 2);
    probe_ch('\n');
}

static void run(const char *name, int which)
{
    struct RastPort *rp = win->RPort;

    P_SECTION(name);
    /* a clean window and RastPort */
    SetAPen(rp, 0); SetBPen(rp, 0); SetDrMd(rp, JAM2); SetAfPt(rp, NULL, 0); SetDrPt(rp, 0xFFFF);
    BNDRYOFF(rp); rp->Mask = 0xFF; rp->AOlPen = 0;
    RectFill(rp, 0, 0, win->Width - 1, win->Height - 1);
    SetAPen(rp, 1);
    switch (which) {
    case 1: SetOPen(rp, 3); break;
    case 2: SetAfPt(rp, chip_ptrn, 1); break;
    case 3: SetDrPt(rp, 0xF0F0); break;
    case 4: rp->Mask = 0x02; break;
    case 5: SetDrMd(rp, JAM2 | INVERSVID); SetAPen(rp, 2); SetBPen(rp, 3); break;
    case 6: SetDrMd(rp, COMPLEMENT); break;
    case 7: SetAPen(rp, 3); SetBPen(rp, 2); SetOPen(rp, 2); SetAfPt(rp, chip_ptrn, 1); SetDrPt(rp, 0xAAAA); break;
    }
    RefreshGList(&gstr, win, NULL, 5);
    census("string", 18, 18, 104, 12);
    census("prop old", 20, 40, 100, 10);
    census("prop new", 20, 60, 100, 10);
    census("button", 140, 20, 60, 12);
    census("image", 140, 40, 16, 8);
    rpstate();
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    /* image data has to be in chip memory */
    {
        UWORD *chip = (UWORD *)AllocMem(sizeof(idata), MEMF_CHIP);
        WORD i;

        if (!chip)
            return 20;
        for (i = 0; i < 8; i++)
            chip[i] = idata[i];
        img.ImageData = chip;
    }
    gstr.NextGadget = &gprop1; gprop1.NextGadget = &gprop2; gprop2.NextGadget = &gbool; gbool.NextGadget = &gimg;
    win = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 12, WA_Width, 260, WA_Height, 90,
                         WA_Flags, WFLG_BORDERLESS | WFLG_ACTIVATE, WA_Gadgets, (ULONG)&gstr, TAG_END);
    if (!win)
        return 20;
    Delay(10);

    run("clean RastPort", 0);
    run("SetOPen 3", 1);
    run("area pattern", 2);
    run("line pattern F0F0", 3);
    run("Mask 2", 4);
    run("JAM2 INVERSVID pens 2/3", 5);
    run("COMPLEMENT", 6);
    run("everything", 7);

    CloseWindow(win);
    probe_flush();
    return 0;
}
