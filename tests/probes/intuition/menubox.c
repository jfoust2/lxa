/*
 * Probe: which box Intuition draws around menu items that are narrower than,
 * wider than or beside their menu's title, on low and high resolution
 * screens.  The box is found on the screen: screen pen 3, box pens 0/1.
 * rdd: time 40
 */
#include <string.h>
#include <exec/types.h>
#include <exec/io.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/displayinfo.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;
static struct IOStdReq *in;

static void ev(UBYTE cls, UWORD code, UWORD qual, WORD x, WORD y)
{
    static struct InputEvent ie;
    memset(&ie, 0, sizeof(ie));
    ie.ie_Class = cls; ie.ie_Code = code; ie.ie_Qualifier = qual; ie.ie_X = x; ie.ie_Y = y;
    in->io_Command = IND_WRITEEVENT; in->io_Data = &ie; in->io_Length = sizeof(ie);
    DoIO((struct IORequest *)in);
    Delay(3);
}

/* menu left, menu width, item 1 left/width, item 2 left/width, text left, top of item 1 */
static const WORD cases[][8] = {
    { 20,  60,  6, 40, 10, 40, 4, 0 },
    { 20,  60, 10, 40, 10, 40, 4, 0 },
    { 20,  60,  0, 40,  0, 40, 4, 0 },
    { 20,  60,  0, 60,  0, 60, 4, 0 },
    { 20,  60,  6, 40, 10, 40, 0, 0 },
    { 20,  60, 10, 40,  6, 40, 0, 0 },
    { 20,  20,  6, 40, 10, 40, 0, 0 },
    { 20, 100,  6, 40, 10, 40, 0, 0 },
    { 20, 100, 30, 40, 30, 40, 0, 0 },
    { 20,  60, 80, 40, 80, 40, 0, 0 },
    { 40,  60,-20, 40,-20, 40, 0, 0 },
    { 40,  60,-20,100,-20, 40, 0, 0 },
    { 20,  60,  2, 58,  2, 58, 0, 0 },
    { 20,  60,  0, 40,  0, 40, 0, 6 },
};

int main(void)
{
    static struct IntuiText t1 = { 0, 1, JAM1, 0, 0, NULL, (STRPTR)"l", NULL };
    static struct IntuiText t2 = { 0, 1, JAM1, 0, 0, NULL, (STRPTR)"l", NULL };
    static struct MenuItem b, a;
    static struct Menu m;
    struct MsgPort *port = CreatePort(NULL, 0);
    WORD k, c, x, y;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 37);
    in = (struct IOStdReq *)CreateExtIO(port, sizeof(struct IOStdReq));
    if (!IntuitionBase || !GfxBase || !in || OpenDevice("input.device", 0, (struct IORequest *)in, 0))
        return 20;
    for (k = 0; k < 2; k++)
    {
        WORD w = k ? 640 : 320;
        struct Screen *s = OpenScreenTags(NULL, SA_Width, w, SA_Height, 200, SA_Depth, 2,
                                          SA_DisplayID, k ? HIRES_KEY : LORES_KEY, TAG_END);
        struct Window *win;

        P_SECTION(k ? "hires" : "lores");
        if (!s) { probe_s("no screen\n"); continue; }
        win = OpenWindowTags(NULL, WA_CustomScreen, s, WA_Left, 0, WA_Top, 0, WA_Width, w, WA_Height, 200,
                             WA_Flags, WFLG_BORDERLESS | WFLG_BACKDROP | WFLG_ACTIVATE, TAG_END);
        SetRast(win->RPort, 3);
        for (c = 0; c < sizeof(cases) / sizeof(cases[0]); c++)
        {
            const WORD *q = cases[c];
            WORD l = -1, r = -1, t = -1, bo = -1, tx = -1;

            memset(&a, 0, sizeof(a)); memset(&b, 0, sizeof(b)); memset(&m, 0, sizeof(m));
            t1.LeftEdge = t2.LeftEdge = q[6];
            a.NextItem = &b; a.LeftEdge = q[2]; a.TopEdge = q[7]; a.Width = q[3]; a.Height = 10;
            b.LeftEdge = q[4]; b.TopEdge = 14 + q[7]; b.Width = q[5]; b.Height = 10;
            a.Flags = b.Flags = ITEMTEXT | ITEMENABLED | HIGHCOMP;
            a.ItemFill = &t1; b.ItemFill = &t2;
            m.LeftEdge = q[0]; m.Width = q[1]; m.Height = 10; m.Flags = MENUENABLED; m.MenuName = "M"; m.FirstItem = &a;
            SetMenuStrip(win, &m);
            ev(IECLASS_POINTERPOS, 0, 0, (q[0] + 10) << (1 - k), 4);
            ev(IECLASS_RAWMOUSE, IECODE_RBUTTON, IEQUALIFIER_RBUTTON | IEQUALIFIER_RELATIVEMOUSE, 0, 0);
            Delay(4);
            for (x = 0; x < 260; x++)
                if (ReadPixel(&s->RastPort, x, s->BarHeight + 12) != 3) { if (l < 0) l = x; r = x; }
            for (y = s->BarHeight + 1; y < 60; y++)
                if (ReadPixel(&s->RastPort, l, y) != 3) { if (t < 0) t = y; bo = y; }
            for (x = l + 3; x < r - 2 && tx < 0; x++)
                if (ReadPixel(&s->RastPort, x, s->BarHeight + 6 + q[7]) == 0) tx = x;
            for (y = 0; y < 8; y++) { probe_dec(q[y]); probe_ch(' '); }
            probe_s(": box x "); probe_dec(l); probe_ch('-'); probe_dec(r);
            probe_s(" y "); probe_dec(t); probe_ch('-'); probe_dec(bo);
            probe_s(" text "); probe_dec(tx);
            probe_s(" jazz "); probe_dec(m.JazzX); probe_ch(','); probe_dec(m.JazzY);
            probe_s(" beat "); probe_dec(m.BeatX); probe_ch(','); probe_dec(m.BeatY); probe_ch('\n');
            ev(IECLASS_RAWMOUSE, IECODE_RBUTTON | IECODE_UP_PREFIX, IEQUALIFIER_RELATIVEMOUSE, 0, 0);
            ClearMenuStrip(win);
        }
        CloseWindow(win);
        CloseScreen(s);
    }
    CloseDevice((struct IORequest *)in);
    probe_flush();
    return 0;
}
