/*
 * Probe: the state of a requester's RastPort (ReqLayer->rp) after
 * Request().  DPaint II/III mark the chosen entries of "Choose Screen
 * Format" with SetAPen(rp, 1) + RectFill() over a gadget of the requester
 * and no SetDrMd() before it; on 3.1 the entries appear inverted.  Prints
 * the RastPort fields after Request() and the pens of a few pixels before
 * and after such a RectFill().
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

static UWORD __chip imgdata[2 * 11 * 5];   /* 80x11, 2 planes, all 0 */

static void rpstate(const char *what, struct RastPort *rp)
{
    P_SECTION(what);
    P_LONG("DrawMode", rp->DrawMode);
    P_LONG("FgPen", rp->FgPen);
    P_LONG("BgPen", rp->BgPen);
    P_LONG("AOlPen", rp->AOlPen);
    P_LONG("Mask", rp->Mask);
    P_HEX("Flags", rp->Flags);
    P_BOOL("AreaPtrn set", rp->AreaPtrn != NULL);
    P_BOOL("Font set", rp->Font != NULL);
}

int main(void)
{
    struct Window *win;
    struct Requester req;
    struct Gadget gad;
    struct Image img;
    struct IntuiText it, rt;
    struct RastPort *rp;
    WORD x, y;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;

    win = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 320, WA_Height, 150,
                         WA_Title, (ULONG)"reqrp", WA_Flags, WFLG_ACTIVATE | WFLG_DEPTHGADGET,
                         TAG_DONE);
    if (!win)
        return 20;

    img.LeftEdge = 0; img.TopEdge = 0; img.Width = 80; img.Height = 11; img.Depth = 2;
    img.ImageData = imgdata; img.PlanePick = 0; img.PlaneOnOff = 1; img.NextImage = NULL;

    it.FrontPen = 2; it.BackPen = 1; it.DrawMode = JAM1; it.LeftEdge = 4; it.TopEdge = 2;
    it.ITextFont = NULL; it.IText = (UBYTE *)"Lo-Res"; it.NextText = NULL;

    gad.NextGadget = NULL; gad.LeftEdge = 8; gad.TopEdge = 20; gad.Width = 80; gad.Height = 11;
    gad.Flags = GFLG_GADGIMAGE; gad.Activation = GACT_RELVERIFY | GACT_IMMEDIATE;
    gad.GadgetType = GTYP_BOOLGADGET | GTYP_REQGADGET;
    gad.GadgetRender = &img; gad.SelectRender = NULL; gad.GadgetText = &it;
    gad.MutualExclude = 0; gad.SpecialInfo = NULL; gad.GadgetID = 10; gad.UserData = NULL;

    rt = it; rt.LeftEdge = 8; rt.TopEdge = 4; rt.IText = (UBYTE *)"Format:";

    InitRequester(&req);
    req.LeftEdge = 10; req.TopEdge = 20; req.Width = 200; req.Height = 60;
    req.ReqGadget = &gad; req.ReqText = &rt; req.BackFill = 1;
    req.Flags = NOISYREQ;

    P_BOOL("Request", Request(&req, win));
    WaitTOF(); WaitTOF();
    rp = req.ReqLayer ? req.ReqLayer->rp : NULL;
    P_BOOL("ReqLayer rp", rp != NULL);
    if (rp)
    {
        rpstate("after Request()", rp);

        /* pens of the gadget's top-left pixel and of its text */
        P_LONG("pen 9,21 before", ReadPixel(rp, 9, 21));
        for (y = 22; y < 31; y++)
            for (x = 12; x < 60; x++)
                if (ReadPixel(rp, x, y) == 2)
                    goto found;
    found:
        P_BOOL("text pixel found", y < 31);
        SetAPen(rp, 1);
        rpstate("after SetAPen(1)", rp);
        RectFill(rp, 8, 20, 87, 30);
        P_LONG("pen 9,21 after RectFill", ReadPixel(rp, 9, 21));
        if (y < 31)
            P_LONG("text pixel after RectFill", ReadPixel(rp, x, y));
        rpstate("after RectFill()", rp);
    }

    EndRequest(&req, win);
    CloseWindow(win);
    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
