/*
 * Probe: where the text of a string gadget taller than its font stands:
 * plain, with a StringExtend, and as made by strgclass (GadTools centres
 * it, Fish 922 AllKindsDemo).  Prints the first and last row and column
 * that hold text pixels.
 */
#include <intuition/intuition.h>
#include <intuition/sghooks.h>
#include <intuition/gadgetclass.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static UBYTE buf[40] = "HH", undo[40];
static struct StringInfo si;
static struct StringExtend ext;

static void show(struct Window *w, const char *name, struct Gadget *g)
{
    WORD x, y, y0 = 99, y1 = -1, x0 = 99, x1 = -1, act;

    for (act = 0; act < 2; act++) {
        y0 = 99; y1 = -1; x0 = 99; x1 = -1;
        SetRast(w->RPort, 0);
        if (!act)
            AddGList(w, g, -1, 1, NULL);
        RefreshGList(g, w, NULL, 1);
        if (act)
            ActivateGadget(g, w, NULL);
        WaitTOF(); WaitTOF();
        for (y = 0; y < 60; y++)
            for (x = 0; x < 200; x++)
                if (ReadPixel(w->RPort, x, y)) {
                    if (y < y0) y0 = y;
                    if (y > y1) y1 = y;
                    if (x < x0) x0 = x;
                    if (x > x1) x1 = x;
                }
        probe_s("  "); probe_s(name); probe_s(act ? " active: " : ": "); probe_s("rows "); probe_dec(y0); probe_s(".."); probe_dec(y1);
        probe_s(" columns "); probe_dec(x0); probe_s(".."); probe_dec(x1); probe_ch('\n');
    }
    RemoveGList(w, g, 1);
    if (g->Height == 8) {
        probe_s("  removed while active: selected "); probe_dec((g->Flags & GFLG_SELECTED) != 0);
        probe_s(" cursor "); probe_dec(ReadPixel(w->RPort, 20, 17));   /* below the letters */
        AddGList(w, g, -1, 1, NULL);
        probe_s(" again activated "); probe_dec(ActivateGadget(g, w, NULL) != 0);
        probe_s(" selected "); probe_dec((g->Flags & GFLG_SELECTED) != 0);
        probe_ch('\n');
        RemoveGList(w, g, 1);
    }
}

int main(void)
{
    static const WORD heights[] = { 6, 8, 9, 10, 13, 14, 17, 24 };
    struct Window *w;
    WORD i, k;

    IntuitionBase = OpenLibrary("intuition.library", 39);
    GfxBase = OpenLibrary("graphics.library", 39);
    if (!IntuitionBase || !GfxBase)
        return 20;
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 300, WA_Height, 80,
                       WA_Flags, WFLG_ACTIVATE | WFLG_BORDERLESS, TAG_END);
    if (!w)
        return 20;
    for (k = 0; k < 4; k++) {
        P_SECTION(k == 0 ? "plain" : k == 1 ? "StringExtend, no font" : k == 2 ? "StringExtend with a font" : "strgclass");
        for (i = 0; i < 8; i++) {
            char name[12] = "height 00";
            name[7] = '0' + heights[i] / 10; name[8] = '0' + heights[i] % 10;
            if (k < 3) {
                struct Gadget g = { NULL, 20, 10, 80, 0, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_STRGADGET };
                struct StringInfo z = { 0 };
                struct StringExtend e = { 0 };
                g.Height = heights[i];
                z.Buffer = buf; z.UndoBuffer = undo; z.MaxChars = 40;
                si = z; ext = e;
                if (k) {
                    si.Extension = &ext;
                    ext.Font = k == 2 ? w->RPort->Font : NULL;
                    ext.Pens[0] = 1; ext.ActivePens[0] = 1;
                    g.Activation |= GACT_STRINGEXTEND;
                }
                g.SpecialInfo = (APTR)&si;
                show(w, name, &g);
            } else {
                struct Gadget *g = (struct Gadget *)NewObject(NULL, "strgclass", GA_Left, 20, GA_Top, 10,
                    GA_Width, 80, GA_Height, heights[i], STRINGA_TextVal, (ULONG)"HH", STRINGA_MaxChars, 40, TAG_END);
                if (g) { show(w, name, g); DisposeObject(g); }
            }
        }
    }
    CloseWindow(w);
    probe_flush();
    return 0;
}
