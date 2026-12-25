/*
 * Probe: a string gadget whose box holds more characters than MaxChars
 * (Fish 517 CWToy): which part it clears, for left, centred and right
 * justified text, inactive and with the cursor at the end.
 */
#include <intuition/intuition.h>
#include <graphics/gfx.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static UBYTE buf[16], undo[16];
static struct StringInfo si;
static struct Gadget gad;
static BOOL g_atend;

static void run(struct Window *w, const char *name, const char *text, WORD max, WORD width, UWORD act, BOOL active)
{
    WORD pos = active ? strlen(text) : 0;

    WORD x, y;

    strcpy((char *)buf, text);
    memset(&si, 0, sizeof(si));
    si.Buffer = buf; si.UndoBuffer = undo; si.MaxChars = max;
    si.BufferPos = g_atend ? strlen(text) : pos;
    memset(&gad, 0, sizeof(gad));
    gad.LeftEdge = 10; gad.TopEdge = 4; gad.Width = width; gad.Height = 10;
    gad.Activation = GACT_RELVERIFY | act; gad.GadgetType = GTYP_STRGADGET;
    gad.SpecialInfo = (APTR)&si;
    SetAPen(w->RPort, 3);
    RectFill(w->RPort, 0, 0, 119, 19);
    AddGList(w, &gad, -1, 1, NULL);
    RefreshGList(&gad, w, NULL, 1);
    if (active)
        ActivateGadget(&gad, w, NULL);
    Delay(10);
    P_SECTION(name);
    probe_s("DispCount "); probe_dec(si.DispCount); probe_s(" DispPos "); probe_dec(si.DispPos); probe_ch('\n');
    for (y = 3; y < 13; y++) {
        for (x = 6; x < 84; x++)
            probe_ch((char)('0' + ReadPixel(w->RPort, x, y)));
        probe_ch('\n');
    }
    RemoveGList(w, &gad, 1);
}

int main(void)
{
    struct Window *w;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 120, WA_Height, 20,
                       WA_Flags, WFLG_BORDERLESS | WFLG_ACTIVATE, TAG_END);
    if (!w)
        return 20;
    run(w, "MaxChars 4", "12", 4, 62, 0, FALSE);
    run(w, "MaxChars 4, full", "123", 4, 62, 0, FALSE);
    run(w, "MaxChars 4, full, cursor", "123", 4, 62, 0, TRUE);
    run(w, "MaxChars 4, centred", "12", 4, 62, GACT_STRINGCENTER, FALSE);
    run(w, "MaxChars 4, right", "12", 4, 62, GACT_STRINGRIGHT, FALSE);
    run(w, "MaxChars 4, right, cursor", "12", 4, 62, GACT_STRINGRIGHT, TRUE);
    run(w, "MaxChars 1", "", 1, 62, 0, FALSE);
    run(w, "MaxChars 7, box of 7", "12", 7, 62, 0, FALSE);
    run(w, "MaxChars 8, box of 7", "1234567", 8, 62, 0, TRUE);
    /* the cursor behind the text of an inactive gadget (Fish 35 DirUtil) */
    g_atend = TRUE;
    run(w, "cursor at the end, centred, inactive", "12", 16, 62, GACT_STRINGCENTER, FALSE);
    run(w, "cursor at the end, right, inactive", "12", 16, 62, GACT_STRINGRIGHT, FALSE);
    run(w, "cursor at the end, centred, full", "1234567", 16, 62, GACT_STRINGCENTER, FALSE);
    run(w, "cursor at the end, right, full", "1234567", 16, 62, GACT_STRINGRIGHT, FALSE);
    CloseWindow(w);
    probe_flush();
    return 0;
}
