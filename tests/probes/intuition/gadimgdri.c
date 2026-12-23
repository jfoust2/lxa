/*
 * Probe: what an image subclass of imageclass is given when Intuition draws
 * it as a boolean gadget's GadgetRender (GFLG_GADGIMAGE): IM_DRAW or
 * IM_DRAWFRAME, the DrawInfo (NULL? the screen's?), the state, and the
 * same for a selected GADGHIMAGE gadget's SelectRender and a disabled
 * gadget.  reqtools' button images take their text pen from imp_DrInfo:
 * lxa passed NULL and the labels came out in pen 0 (Fish QuadraComposer).
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/classes.h>
#include <intuition/classusr.h>
#include <intuition/imageclass.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
typedef ULONG (*DispFn)(register Class *cl __asm("a0"), register Object *o __asm("a2"),
                       register Msg m __asm("a1"));

static Class *cls;
static struct DrawInfo *scrdri;
static LONG n_draw, n_frame, n_other, last_state, last_dri_kind;

static ULONG dispatch(register Class *cl __asm("a0"), register Object *o __asm("a2"),
                      register Msg m __asm("a1"))
{
    if (m->MethodID == IM_DRAW || m->MethodID == IM_DRAWFRAME)
    {
        struct impDraw *d = (struct impDraw *)m;
        if (m->MethodID == IM_DRAW) n_draw++; else n_frame++;
        last_state = d->imp_State;
        last_dri_kind = 0;
        if (d->imp_DrInfo)
        {
            /* the screen's pens (whether it is the very same DrawInfo the
             * program got from GetScreenDrawInfo is not asked here) */
            LONG i;
            last_dri_kind = 1;
            for (i = 0; i < NUMDRIPENS; i++)
                if (d->imp_DrInfo->dri_Pens[i] != scrdri->dri_Pens[i])
                    last_dri_kind = 2;
        }
        return 0;
    }
    if (m->MethodID != OM_NEW && m->MethodID != OM_DISPOSE && m->MethodID != OM_SET &&
        m->MethodID != OM_GET && m->MethodID != OM_UPDATE)
        n_other++;
    return ((DispFn)cl->cl_Super->cl_Dispatcher.h_Entry)(cl->cl_Super, o, m);
}

static void report(const char *label)
{
    probe_s(label);
    probe_s(": IM_DRAW "); probe_dec(n_draw);
    probe_s(" IM_DRAWFRAME "); probe_dec(n_frame);
    probe_s(" state "); probe_dec(last_state);
    probe_s(" dri ");
    probe_s(last_dri_kind == 0 ? "NULL" : last_dri_kind == 1 ? "with the screen's pens" : "with other pens");
    probe_ch('\n');
    n_draw = n_frame = 0; last_state = -1; last_dri_kind = -1;
}

int main(void)
{
    struct Screen *s;
    struct Window *w;
    Object *img, *simg;
    static struct Gadget g1, g2, g3;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    if (!IntuitionBase) return 20;
    s = LockPubScreen(NULL);
    scrdri = GetScreenDrawInfo(s);
    cls = MakeClass(NULL, (ClassID)IMAGECLASS, NULL, 0, 0);
    if (!cls) return 20;
    cls->cl_Dispatcher.h_Entry = (ULONG (*)())dispatch;
    img = NewObject(cls, NULL, IA_Width, 40, IA_Height, 12, TAG_END);
    simg = NewObject(cls, NULL, IA_Width, 40, IA_Height, 12, TAG_END);
    if (!img || !simg) return 20;

    g1.LeftEdge = 10; g1.TopEdge = 20; g1.Width = 40; g1.Height = 12;
    g1.Flags = GFLG_GADGIMAGE | GFLG_GADGHCOMP; g1.Activation = GACT_RELVERIFY;
    g1.GadgetType = GTYP_BOOLGADGET; g1.GadgetRender = img; g1.GadgetID = 1;

    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 200, WA_Height, 60,
                       WA_Gadgets, (ULONG)&g1, WA_IDCMP, 0, WA_PubScreen, (ULONG)s, TAG_DONE);
    if (!w) return 20;
    Delay(10);
    report("normal, at OpenWindow");

    g2 = g1; g2.NextGadget = NULL; g2.LeftEdge = 60; g2.GadgetID = 2;
    g2.Flags = GFLG_GADGIMAGE | GFLG_GADGHIMAGE | GFLG_SELECTED;
    g2.Activation = GACT_RELVERIFY | GACT_TOGGLESELECT; g2.SelectRender = simg;
    AddGadget(w, &g2, -1);
    RefreshGList(&g2, w, NULL, 1);
    report("selected GADGHIMAGE (SelectRender)");

    g3 = g1; g3.NextGadget = NULL; g3.LeftEdge = 110; g3.GadgetID = 3;
    g3.Flags = GFLG_GADGIMAGE | GFLG_GADGHCOMP | GFLG_DISABLED;
    AddGadget(w, &g3, -1);
    RefreshGList(&g3, w, NULL, 1);
    report("disabled");

    RemoveGadget(w, &g3);
    RemoveGadget(w, &g2);
    CloseWindow(w);
    DisposeObject(simg);
    DisposeObject(img);
    FreeClass(cls);
    FreeScreenDrawInfo(s, scrdri);
    UnlockPubScreen(NULL, s);
    CloseLibrary(IntuitionBase);
    return 0;
}
