/*
 * Probe: the font of a gadget's label.  Fish 685 Yat-Z labels its ROLL
 * button with an IntuiText in topaz 9 (TOPAZ_SIXTY); lxa drew it in the
 * window's font.  For labels with and without ITextFont, with styles, and
 * with another font or style in the window's RastPort, the box and the
 * number of label pixels are printed; then the RastPort's font and style.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <graphics/text.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct TextAttr t8 = { (STRPTR)"topaz.font", 8, 0, 0 }, t9 = { (STRPTR)"topaz.font", 9, 0, 0 };
static struct TextAttr t8b = { (STRPTR)"topaz.font", 8, FSF_BOLD, 0 }, t9u = { (STRPTR)"topaz.font", 9, FSF_UNDERLINED, 0 };
static struct IntuiText it2 = { 1, 0, JAM1, 60, 10, NULL, (UBYTE *)"two", NULL };
static struct IntuiText it = { 1, 0, JAM1, 10, 4, NULL, (UBYTE *)"ROLL_", &it2 };
static struct Gadget g = { NULL, 20, 20, 120, 24, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_BOOLGADGET,
                           NULL, NULL, &it, 0, NULL, 1, NULL };
static struct Window *w;

static void one(const char *name, struct TextAttr *a, struct TextAttr *b)
{
    WORD x, y, k;

    it.ITextFont = a; it2.ITextFont = b;
    SetAPen(w->RPort, 0); SetDrMd(w->RPort, JAM2);
    RectFill(w->RPort, 0, 0, w->Width - 1, w->Height - 1);
    RefreshGList(&g, w, NULL, 1);
    probe_s(name);
    for (k = 0; k < 2; k++) {
        WORD x0 = -1, x1 = -1, y0 = -1, y1 = -1, n = 0;
        for (y = 0; y < w->Height; y++)
            for (x = k ? 78 : 0; x < (k ? w->Width : 78); x++)
                if (ReadPixel(w->RPort, x, y) == 1) {
                    n++;
                    if (x0 < 0 || x < x0) x0 = x;
                    if (x > x1) x1 = x;
                    if (y0 < 0) y0 = y;
                    y1 = y;
                }
        probe_s(k ? " | second " : ": first "); probe_dec(n); probe_s(" at "); probe_dec(x0); probe_ch(','); probe_dec(y0);
        probe_s(".."); probe_dec(x1); probe_ch(','); probe_dec(y1);
    }
    probe_s(" | RastPort size "); probe_dec(w->RPort->Font->tf_YSize); probe_s(" style "); probe_dec(w->RPort->AlgoStyle);
    probe_ch('\n');
}

static void all(void)
{
    one("no fonts", NULL, NULL);
    one("topaz 9, none", &t9, NULL);
    one("none, topaz 9", NULL, &t9);
    one("topaz 8, topaz 8", &t8, &t8);
    one("topaz 8 bold, none", &t8b, NULL);
    one("topaz 9 underlined, none", &t9u, NULL);
}

int main(void)
{
    struct TextFont *f9;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 160, WA_Height, 60, WA_Flags, WFLG_BORDERLESS, TAG_END);
    f9 = OpenFont(&t9);
    if (!w || !f9)
        return 20;
    AddGList(w, &g, -1, 1, NULL);
    P_SECTION("window's own font");
    all();
    P_SECTION("SetFont topaz 9 in the window's RastPort");
    SetFont(w->RPort, f9);
    all();
    P_SECTION("and bold soft style");
    SetSoftStyle(w->RPort, FSF_BOLD, FSF_BOLD);
    all();
    CloseWindow(w);
    CloseFont(f9);
    probe_flush();
    return 0;
}
