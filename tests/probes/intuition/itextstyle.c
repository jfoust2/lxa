/*
 * Probe: the style of an IntuiText's font.  TextPaint (Fish 346) gives the
 * texts of its "about" requester a TextAttr with FSF_BOLD or
 * FSF_BOLD|FSF_UNDERLINED in ta_Style; 3.1 draws them emboldened and
 * underlined.  Prints, per style: IntuiTextLength(), the number of set
 * pixels of the text, of the row below the baseline, and the RastPort's
 * AlgoStyle afterwards.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <graphics/text.h>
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

static void one(const char *label, UBYTE style, BOOL withfont, UBYTE rpstyle)
{
    struct TextAttr ta;
    struct IntuiText it;
    struct RastPort *rp = win->RPort;
    LONG total = 0, under = 0, right = -1;
    WORD x, y;

    ta.ta_Name = (STRPTR)"topaz.font"; ta.ta_YSize = 8; ta.ta_Style = style; ta.ta_Flags = 0;
    it.FrontPen = 1; it.BackPen = 0; it.DrawMode = JAM1; it.LeftEdge = 0; it.TopEdge = 0;
    it.ITextFont = withfont ? &ta : NULL; it.IText = (UBYTE *)"Hamburg"; it.NextText = NULL;

    SetAPen(rp, 0);
    RectFill(rp, 10, 20, 150, 40);
    SetSoftStyle(rp, rpstyle, 0xff);
    PrintIText(rp, &it, 20, 24);
    for (y = 20; y <= 40; y++)
        for (x = 10; x <= 150; x++)
            if (ReadPixel(rp, x, y) == 1) {
                total++;
                if (y == 24 + 7) under++;        /* the row below topaz 8's baseline */
                if (x > right) right = x;
            }
    P_SECTION(label);
    P_LONG("IntuiTextLength", IntuiTextLength(&it));
    P_LONG("pixels", total);
    P_LONG("pixels in the underline row", under);
    P_LONG("rightmost pixel", right - 20);
    P_HEX("AlgoStyle after", rp->AlgoStyle);
    SetSoftStyle(rp, 0, 0xff);
}

int main(void)
{
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 37);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    win = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 300, WA_Height, 80,
                         WA_Title, (ULONG)"itextstyle", WA_Flags, WFLG_ACTIVATE, TAG_DONE);
    if (!win)
        return 20;
    one("plain", 0, TRUE, 0);
    one("bold", FSF_BOLD, TRUE, 0);
    one("underlined", FSF_UNDERLINED, TRUE, 0);
    one("italic", FSF_ITALIC, TRUE, 0);
    one("bold underlined", FSF_BOLD | FSF_UNDERLINED, TRUE, 0);
    one("plain font, RastPort bold", 0, TRUE, FSF_BOLD);
    one("no font, RastPort bold", 0, FALSE, FSF_BOLD);
    one("no font, RastPort plain", 0, FALSE, 0);
    CloseWindow(win);
    probe_flush();
    return 0;
}
