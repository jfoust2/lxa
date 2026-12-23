/*
 * Probe: OpenScreen() with an out-of-range NewScreen.Depth.
 * Fred Fish 571 Gwin's examples (Manx C) open a 640x200 screen with
 * Depth -1; on 3.1 the program then ends with return code 10000.  Which
 * depths does 3.1 accept, and what depth does the screen get?  (Depth 0
 * and no SA_Depth give one plane.)
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/modeid.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <inline/exec.h>
#include <inline/intuition.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase = NULL;

static void try_depth(WORD depth)
{
    struct NewScreen ns;
    struct Screen *s;

    ns.LeftEdge = 0;
    ns.TopEdge = 0;
    ns.Width = 640;
    ns.Height = 200;
    ns.Depth = depth;
    ns.DetailPen = 0;
    ns.BlockPen = 1;
    ns.ViewModes = HIRES;
    ns.Type = CUSTOMSCREEN;
    ns.Font = NULL;
    ns.DefaultTitle = (UBYTE *)"screendepth probe";
    ns.Gadgets = NULL;
    ns.CustomBitMap = NULL;

    probe_s("Depth ");
    probe_dec(depth);
    probe_s(": ");
    s = OpenScreen(&ns);
    if (!s) {
        probe_s("NULL\n");
        return;
    }
    probe_s("opened, BitMap.Depth ");
    probe_dec(s->BitMap.Depth);
    probe_s(", RastPort.BitMap->Depth ");
    probe_dec(s->RastPort.BitMap ? s->RastPort.BitMap->Depth : -1);
    probe_ch('\n');
    CloseScreen(s);
}

int main(void)
{
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 0);
    if (!IntuitionBase) {
        probe_s("no intuition.library\n");
        probe_flush();
        return 0;
    }
    P_SECTION("OpenScreen NewScreen.Depth");
    try_depth(-1);
    try_depth(0);
    try_depth(1);
    try_depth(8);
    try_depth(9);
    try_depth(24);
    {
        struct Screen *s = OpenScreenTags(NULL, SA_Width, 640, SA_Height, 200,
                                          SA_DisplayID, HIRES_KEY, SA_Title, (ULONG)"screendepth probe",
                                          TAG_DONE);
        probe_s("OpenScreenTags without SA_Depth: ");
        if (s) {
            probe_s("BitMap.Depth ");
            probe_dec(s->BitMap.Depth);
            probe_ch('\n');
            CloseScreen(s);
        } else
            probe_s("NULL\n");
    }
    CloseLibrary((struct Library *)IntuitionBase);
    probe_flush();
    return 0;
}
