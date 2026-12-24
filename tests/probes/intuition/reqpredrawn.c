/*
 * Probe: a PREDRAWN requester.  Convert (Fish 801) draws its "about" panel
 * into a bitmap of its own and shows it with Request(): Flags PREDRAWN,
 * ImageBMap = that bitmap.  Prints the pens of the requester's layer for a
 * predrawn bitmap of the requester's size, one larger than the requester,
 * one with fewer planes than the screen, PREDRAWN together with a border,
 * text, a gadget and BackFill, and PREDRAWN without a bitmap.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfxmacros.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <inline/exec.h>
#include <inline/intuition.h>
#include <inline/graphics.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;

static struct Window *win;
static UWORD __chip imgdata[2 * 8 * 2] = {
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff };
static WORD bxy[] = { 0, 0, 59, 0, 59, 23, 0, 23, 0, 0 };

/* a w x h bitmap of depth planes: pen 1 frame two pixels in, pen 2 block at
 * the top left, pen 3 (if two planes) block at the bottom right */
static BOOL mkbm(struct BitMap *bm, struct RastPort *rp, WORD w, WORD h, WORD depth)
{
    WORD i;

    InitBitMap(bm, depth, w, h);
    for (i = 0; i < depth; i++) {
        bm->Planes[i] = AllocRaster(w, h);
        if (!bm->Planes[i])
            return FALSE;
        BltClear(bm->Planes[i], RASSIZE(w, h), 0);
    }
    InitRastPort(rp);
    rp->BitMap = bm;
    SetAPen(rp, 1);
    Move(rp, 2, 2); Draw(rp, w - 3, 2); Draw(rp, w - 3, h - 3); Draw(rp, 2, h - 3); Draw(rp, 2, 2);
    SetAPen(rp, 2);
    RectFill(rp, 4, 4, 11, 7);
    SetAPen(rp, 3);
    RectFill(rp, w - 12, h - 8, w - 5, h - 5);
    return TRUE;
}

static void freebm(struct BitMap *bm, WORD w, WORD h)
{
    WORD i;

    for (i = 0; i < bm->Depth; i++)
        if (bm->Planes[i])
            FreeRaster(bm->Planes[i], w, h);
}

/* the requester's area on the screen, one character per two pixels, every
 * second row */
static void grid(struct Requester *r)
{
    struct RastPort *rp = &win->WScreen->RastPort;
    WORD x0 = win->LeftEdge + r->LeftEdge, y0 = win->TopEdge + r->TopEdge, x, y;

    for (y = -2; y < r->Height + 2; y += 2) {
        for (x = -2; x < r->Width + 2; x += 2)
            probe_ch('0' + (char)ReadPixel(rp, x0 + x, y0 + y));
        probe_ch('\n');
    }
}

static void run(const char *label, struct Requester *r)
{
    BOOL ok;

    P_SECTION(label);
    ok = Request(r, win);
    P_BOOL("Request", ok);
    WaitTOF(); WaitTOF();
    P_BOOL("ReqLayer", r->ReqLayer != NULL);
    P_HEX("Flags", r->Flags);
    if (r->ReqLayer) {
        P_BOOL("layer bitmap is the screen's", r->ReqLayer->rp->BitMap == win->WScreen->RastPort.BitMap);
        P_LONG("layer width", r->ReqLayer->bounds.MaxX - r->ReqLayer->bounds.MinX + 1);
        P_LONG("layer height", r->ReqLayer->bounds.MaxY - r->ReqLayer->bounds.MinY + 1);
    }
    grid(r);
    if (ok)
        EndRequest(r, win);
    WaitTOF(); WaitTOF();
}

int main(void)
{
    struct Requester req;
    struct BitMap bm;
    struct RastPort brp;
    struct Border bo;
    struct IntuiText it;
    struct Gadget gad;
    struct Image img;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    win = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 300, WA_Height, 120,
                         WA_Title, (ULONG)"reqpredrawn", WA_Flags, WFLG_ACTIVATE | WFLG_DEPTHGADGET,
                         TAG_DONE);
    if (!win)
        return 20;

    /* 1: bitmap of the requester's size */
    if (mkbm(&bm, &brp, 60, 24, 2)) {
        InitRequester(&req);
        req.LeftEdge = 20; req.TopEdge = 20; req.Width = 60; req.Height = 24;
        req.Flags = PREDRAWN; req.ImageBMap = &bm; req.BackFill = 3;
        run("PREDRAWN, bitmap 60x24, requester 60x24", &req);

        /* 2: the same with a border, text, a gadget and an image */
        bo.LeftEdge = 0; bo.TopEdge = 0; bo.FrontPen = 3; bo.BackPen = 0; bo.DrawMode = JAM1;
        bo.Count = 5; bo.XY = bxy; bo.NextBorder = NULL;
        it.FrontPen = 3; it.BackPen = 0; it.DrawMode = JAM2; it.LeftEdge = 16; it.TopEdge = 10;
        it.ITextFont = NULL; it.IText = (UBYTE *)"XX"; it.NextText = NULL;
        img.LeftEdge = 0; img.TopEdge = 0; img.Width = 16; img.Height = 8; img.Depth = 2;
        img.ImageData = imgdata; img.PlanePick = 3; img.PlaneOnOff = 0; img.NextImage = NULL;
        gad.NextGadget = NULL; gad.LeftEdge = 40; gad.TopEdge = 10; gad.Width = 16; gad.Height = 8;
        gad.Flags = GFLG_GADGIMAGE; gad.Activation = GACT_RELVERIFY | GACT_ENDGADGET;
        gad.GadgetType = GTYP_BOOLGADGET | GTYP_REQGADGET;
        gad.GadgetRender = &img; gad.SelectRender = NULL; gad.GadgetText = NULL;
        gad.MutualExclude = 0; gad.SpecialInfo = NULL; gad.GadgetID = 1; gad.UserData = NULL;
        InitRequester(&req);
        req.LeftEdge = 20; req.TopEdge = 20; req.Width = 60; req.Height = 24;
        req.Flags = PREDRAWN; req.ImageBMap = &bm; req.BackFill = 3;
        req.ReqBorder = &bo; req.ReqText = &it; req.ReqGadget = &gad;
        run("PREDRAWN with border, text and gadget", &req);

        /* 3: requester smaller than the bitmap */
        InitRequester(&req);
        req.LeftEdge = 20; req.TopEdge = 20; req.Width = 40; req.Height = 16;
        req.Flags = PREDRAWN; req.ImageBMap = &bm; req.BackFill = 3;
        run("PREDRAWN, bitmap 60x24, requester 40x16", &req);
        freebm(&bm, 60, 24);
    }

    /* 4: one-plane bitmap on the two-plane screen */
    if (mkbm(&bm, &brp, 60, 24, 1)) {
        InitRequester(&req);
        req.LeftEdge = 20; req.TopEdge = 20; req.Width = 60; req.Height = 24;
        req.Flags = PREDRAWN; req.ImageBMap = &bm; req.BackFill = 3;
        run("PREDRAWN, one-plane bitmap", &req);
        freebm(&bm, 60, 24);
    }

    /* 5: PREDRAWN without a bitmap */
    InitRequester(&req);
    req.LeftEdge = 20; req.TopEdge = 20; req.Width = 60; req.Height = 24;
    req.Flags = PREDRAWN; req.ImageBMap = NULL; req.BackFill = 3;
    run("PREDRAWN, no bitmap", &req);

    CloseWindow(win);
    probe_flush();
    return 0;
}
