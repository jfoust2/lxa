/*
 * Probe: the check mark and the Amiga key in menus, per screen resolution
 * and look: the images of the screen's DrawInfo (dri_CheckMark and
 * dri_AmigaKey) and an open menu as it appears on the screen.  Butcher 2.0
 * has a low resolution screen, where both symbols are narrow.
 * rdd: time 60
 */
#include <string.h>
#include <exec/types.h>
#include <exec/io.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/imageclass.h>
#include <intuition/screens.h>
#include <graphics/gfxbase.h>
#include <graphics/displayinfo.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <clib/graphics_protos.h>
#include <clib/diskfont_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;
struct Library *DiskfontBase = NULL;
static struct IOStdReq *in;

static void ev(UBYTE cls, UWORD code, UWORD qual, WORD x, WORD y)
{
    static struct InputEvent ie;
    memset(&ie, 0, sizeof(ie));
    ie.ie_Class = cls; ie.ie_Code = code; ie.ie_Qualifier = qual;
    ie.ie_X = x; ie.ie_Y = y;
    in->io_Command = IND_WRITEEVENT; in->io_Data = &ie; in->io_Length = sizeof(ie);
    DoIO((struct IORequest *)in);
    Delay(6);
}

static void art(struct RastPort *rp, WORD x0, WORD y0, WORD w, WORD h)
{
    WORD x, y;
    for (y = 0; y < h; y++) {
        probe_s("  ");
        for (x = 0; x < w; x++)
            probe_ch((char)('0' + (ReadPixel(rp, x0 + x, y0 + y) & 7)));
        probe_ch('\n');
    }
}

static void image(const char *what, struct Image *im)
{
    probe_s(what);
    if (!im) { probe_s(": NULL\n"); return; }
    probe_s(im->Depth == CUSTOMIMAGEDEPTH ? ": object " : ": image ");
    probe_dec(im->LeftEdge); probe_ch(','); probe_dec(im->TopEdge); probe_ch(' ');
    probe_dec(im->Width); probe_ch('x'); probe_dec(im->Height); probe_ch('\n');
}

static struct IntuiText t1 = { 0, 1, JAM2, 30, 1, NULL, (UBYTE *)"", NULL };
static struct IntuiText t2 = { 0, 1, JAM2, 30, 1, NULL, (UBYTE *)"T", NULL };
static struct IntuiText t3 = { 0, 1, JAM2, 30, 7, NULL, (UBYTE *)"T", NULL };
static struct Image im = { 30, 3, 8, 4, 1, NULL, 0, 2, NULL };
static struct MenuItem i4 = { NULL, 0, 60, 100, 20, COMMSEQ | CHECKIT | CHECKED | ITEMENABLED | HIGHCOMP, 0, &im, NULL, 'Q', NULL, 0 };
static struct MenuItem i3 = { &i4, 0, 40, 100, 20, ITEMTEXT | COMMSEQ | CHECKIT | CHECKED | ITEMENABLED | HIGHCOMP, 0, &t3, NULL, 'Q', NULL, 0 };
static struct MenuItem i2 = { &i3, 0, 20, 100, 20, ITEMTEXT | COMMSEQ | ITEMENABLED | HIGHCOMP, 0, &t2, NULL, 'Q', NULL, 0 };
static struct IntuiText t4 = { 0, 1, JAM2, 2, 1, NULL, (UBYTE *)"S", NULL };
static struct MenuItem s1 = { NULL, 50, 6, 40, 12, ITEMTEXT | ITEMENABLED | HIGHCOMP, 0, &t4, NULL, 0, NULL, 0 };
static struct MenuItem i1 = { &i2, 0, 0, 100, 20, ITEMTEXT | CHECKIT | CHECKED | ITEMENABLED | HIGHCOMP, 0, &t1, NULL, 0, &s1, 0 };
static struct Menu menu = { NULL, 0, 0, 60, 10, MENUENABLED, (BYTE *)"Menu", &i1, 0, 0, 0, 0 };

/* a menu too close to the right edge, with a sub-menu */
static struct MenuItem q1 = { NULL, 60, 4, 60, 12, ITEMTEXT | ITEMENABLED | HIGHCOMP, 0, &t4, NULL, 0, NULL, 0 };
static struct MenuItem e2 = { NULL, 0, 20, 90, 14, ITEMTEXT | ITEMENABLED | HIGHCOMP, 0, &t4, NULL, 0, NULL, 0 };
static struct MenuItem e1 = { &e2, 0, 0, 90, 20, ITEMTEXT | ITEMENABLED | HIGHCOMP, 0, &t4, NULL, 0, &q1, 0 };
static struct Menu emenu = { NULL, 0, 0, 40, 10, MENUENABLED, (BYTE *)"Menu", &e1, 0, 0, 0, 0 };

/* items that do not start at the menu's edge */
static struct MenuItem o2 = { NULL, 10, 18, 40, 10, ITEMTEXT | ITEMENABLED | HIGHCOMP, 0, &t4, NULL, 0, NULL, 0 };
static struct MenuItem o1 = { &o2, 6, 5, 40, 10, ITEMTEXT | ITEMENABLED | HIGHCOMP, 0, &t4, NULL, 0, NULL, 0 };
static struct Menu omenu = { NULL, 20, 0, 60, 10, MENUENABLED, (BYTE *)"Menu", &o1, 0, 0, 0, 0 };

static void one(const char *what, ULONG id, WORD w, WORD h, BOOL newlook, struct TextAttr *ta)
{
    static UWORD pens[] = { (UWORD)~0 };
    struct Screen *s = OpenScreenTags(NULL, SA_Width, w, SA_Height, h, SA_Depth, 2, SA_DisplayID, id,
                                      SA_Font, (ULONG)ta, newlook ? SA_Pens : TAG_IGNORE, (ULONG)pens, TAG_END);
    struct DrawInfo *dri;
    struct Window *win;
    WORD i;

    P_SECTION(what);
    if (!s) { probe_s("no screen\n"); return; }
    dri = GetScreenDrawInfo(s);
    P_LONG("dri_Version", dri->dri_Version);
    P_LONG("BarHeight", s->BarHeight);
    P_LONG("BarVBorder", s->BarVBorder);
    P_LONG("BarHBorder", s->BarHBorder);
    P_LONG("MenuVBorder", s->MenuVBorder);
    P_LONG("MenuHBorder", s->MenuHBorder);
    image("dri_CheckMark", dri->dri_CheckMark);
    image("dri_AmigaKey", dri->dri_AmigaKey);
    win = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Left, 0, WA_Top, s->BarHeight + 1, WA_Width, 200, WA_Height, 100, WA_Borderless, TRUE,
                         WA_Activate, TRUE, WA_IDCMP, IDCMP_MENUPICK, TAG_END);
    if (win) {
        BOOL lace = (id & LACE) != 0;
        SetRast(win->RPort, 3);
        SetMenuStrip(win, &menu);
        Delay(10);
        ev(IECLASS_POINTERPOS, 0, 0, w == 320 ? 20 : 10, lace ? 8 : 4);
        ev(IECLASS_RAWMOUSE, IECODE_RBUTTON, IEQUALIFIER_RBUTTON | IEQUALIFIER_RELATIVEMOUSE, 0, 0);
        Delay(10);
        probe_s("menu\n");
        art(&s->RastPort, 0, s->BarHeight, 116, 90);
        for (i = 0; i < 12 && !(i1.Flags & HIGHITEM); i++)
            ev(IECLASS_RAWMOUSE, IECODE_NOBUTTON, IEQUALIFIER_RBUTTON | IEQUALIFIER_RELATIVEMOUSE, 0, 6);
        Delay(5);
        probe_s("sub-menu\n");
        art(&s->RastPort, 0, s->BarHeight, 116, 28);
        ev(IECLASS_RAWMOUSE, IECODE_RBUTTON | IECODE_UP_PREFIX, IEQUALIFIER_RELATIVEMOUSE, 0, 0);
        ClearMenuStrip(win);
        SetMenuStrip(win, &omenu);
        ev(IECLASS_POINTERPOS, 0, 0, w == 320 ? 60 : 30, lace ? 8 : 4);
        ev(IECLASS_RAWMOUSE, IECODE_RBUTTON, IEQUALIFIER_RBUTTON | IEQUALIFIER_RELATIVEMOUSE, 0, 0);
        Delay(10);
        probe_s("offset menu\n");
        art(&s->RastPort, 0, s->BarHeight, 90, 38);
        ev(IECLASS_RAWMOUSE, IECODE_RBUTTON | IECODE_UP_PREFIX, IEQUALIFIER_RELATIVEMOUSE, 0, 0);
        ClearMenuStrip(win);
        emenu.LeftEdge = w - 60;
        SetMenuStrip(win, &emenu);
        ev(IECLASS_POINTERPOS, 0, 0, w == 320 ? 2 * (w - 45) : w - 45, lace ? 8 : 4);
        ev(IECLASS_RAWMOUSE, IECODE_RBUTTON, IEQUALIFIER_RBUTTON | IEQUALIFIER_RELATIVEMOUSE, 0, 0);
        Delay(10);
        probe_s("menu at the right edge\n");
        art(&s->RastPort, w - 130, s->BarHeight, 130, 42);
        for (i = 0; i < 12 && !(e1.Flags & HIGHITEM); i++)
            ev(IECLASS_RAWMOUSE, IECODE_NOBUTTON, IEQUALIFIER_RBUTTON | IEQUALIFIER_RELATIVEMOUSE, 0, 6);
        Delay(5);
        probe_s("sub-menu at the right edge\n");
        art(&s->RastPort, w - 130, s->BarHeight, 130, 30);
        ev(IECLASS_RAWMOUSE, IECODE_RBUTTON | IECODE_UP_PREFIX, IEQUALIFIER_RELATIVEMOUSE, 0, 0);
        ClearMenuStrip(win);
        CloseWindow(win);
    }
    FreeScreenDrawInfo(s, dri);
    CloseScreen(s);
}

int main(void)
{
    struct TextAttr topaz8 = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct TextAttr topaz11 = { (STRPTR)"topaz.font", 11, 0, 0 };
    struct TextAttr topaz9 = { (STRPTR)"topaz.font", 9, 0, 0 };
    struct MsgPort *port = CreatePort(NULL, 0);

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 37);
    in = (struct IOStdReq *)CreateExtIO(port, sizeof(struct IOStdReq));
    DiskfontBase = OpenLibrary("diskfont.library", 37);
    OpenDiskFont(&topaz11);
    if (!IntuitionBase || !GfxBase || !DiskfontBase || !in || OpenDevice("input.device", 0, (struct IORequest *)in, 0))
        return 20;
    one("lores old look", LORES_KEY, 320, 200, FALSE, &topaz8);
    one("lores new look", LORES_KEY, 320, 200, TRUE, &topaz8);
    one("lores new look topaz 9", LORES_KEY, 320, 200, TRUE, &topaz9);
    one("lores new look topaz 11", LORES_KEY, 320, 200, TRUE, &topaz11);
    one("lores lace old look", LORESLACE_KEY, 320, 400, FALSE, &topaz8);
    one("hires old look", HIRES_KEY, 640, 200, FALSE, &topaz8);
    one("hires new look topaz 11", HIRES_KEY, 640, 200, TRUE, &topaz11);
    one("hires new look", HIRES_KEY, 640, 200, TRUE, &topaz8);
    one("hires lace new look", HIRESLACE_KEY, 640, 400, TRUE, &topaz8);
    CloseDevice((struct IORequest *)in);
    probe_flush();
    return 0;
}
