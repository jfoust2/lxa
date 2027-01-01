/*
 * Probe (Phase 253): what imageclass itself draws - without IA_Data, with
 * it, by IM_DRAW in two states and by IM_DRAWFRAME.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/imageclass.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/utility_protos.h>
#include <inline/exec.h>
#include <inline/intuition.h>
#include <inline/graphics.h>
#include <inline/utility.h>
#include <graphics/gfxbase.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;
struct Library *UtilityBase = NULL;

static UWORD dat[] = { 0xf0f0, 0x0f0f, 0xffff, 0x8001, 0xaaaa, 0x5555, 0xff00, 0xff00, 0x0ff0, 0x0ff0, 0x00ff, 0x3c3c };

int main(void)
{
    struct TagItem wt[] = { { WA_Left, 10 }, { WA_Top, 20 }, { WA_Width, 100 }, { WA_Height, 50 }, { TAG_DONE } };
    struct Window *w;
    int k, m, x, y;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    UtilityBase = OpenLibrary((STRPTR)"utility.library", 39);
    w = OpenWindowTagList(NULL, wt);
    for (k = 0; k < 8; k++)
    {
        UWORD *chip = AllocMem(sizeof dat, MEMF_CHIP);
        struct TagItem it[] = { { IA_Width, 16 }, { IA_Height, 6 }, { k >= 2 ? IA_Data : TAG_IGNORE, (ULONG)chip }, { k & 1 || k == 6 ? IA_FGPen : TAG_IGNORE, k == 6 ? 3 : k == 7 ? 1 : 2 }, { k == 1 || k >= 4 ? IA_BGPen : TAG_IGNORE, k == 7 ? 3 : 1 }, { TAG_DONE } };
        Object *o;
        CopyMem(dat, chip, sizeof dat);
        o = NewObjectA(NULL, (STRPTR)"imageclass", it);
        for (m = 0; m < 3; m++)
        {
            struct impDraw d;
            ULONG r;
            SetAPen(w->RPort, 3); RectFill(w->RPort, 10, 15, 60, 40);
            SetAPen(w->RPort, 1); SetBPen(w->RPort, 0); SetDrMd(w->RPort, JAM1);
            d.MethodID = m == 2 ? IM_DRAWFRAME : IM_DRAW; d.imp_RPort = w->RPort; d.imp_Offset.X = 12; d.imp_Offset.Y = 17;
            d.imp_State = m == 1 ? IDS_SELECTED : IDS_NORMAL; d.imp_DrInfo = NULL; d.imp_Dimensions.Width = 20; d.imp_Dimensions.Height = 8;
            r = CallHookPkt(&OCLASS(o)->cl_Dispatcher, o, &d);
            probe_s(k == 0 ? "no data, no pens" : k == 1 ? "no data, pens 2/1" : k == 2 ? "data, no pens" : k == 3 ? "data, pen 2" : k == 4 ? "data, background pen 1" : k == 5 ? "data, pens 2/1" : k == 6 ? "data, pens 3/1" : "data, pens 1/3");
            probe_s(m == 0 ? " normal " : m == 1 ? " selected " : " frame "); probe_dec(r); probe_ch('\n');
            for (y = 15; y < 27; y++) { probe_s("   "); for (x = 10; x < 36; x++) probe_ch('0' + ReadPixel(w->RPort, x, y)); probe_ch('\n'); }
        }
        DisposeObject(o); FreeMem(chip, sizeof dat);
    }
    CloseWindow(w);
    CloseLibrary(UtilityBase); CloseLibrary((struct Library *)GfxBase); CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
