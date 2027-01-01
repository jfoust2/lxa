/*
 * Probe (Phase 253): the state in which buttongclass and frbuttonclass draw
 * their image in active and inactive windows, in the border and inside.
 * MultiView's scroll arrows turn grey with their window.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <intuition/imageclass.h>
#include <intuition/screens.h>
#include <graphics/gfxbase.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/utility_protos.h>
#include <clib/graphics_protos.h>
#include <inline/graphics.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/intuition.h>
#include <inline/utility.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;
struct IntuitionBase *IntuitionBase = NULL;
struct Library *UtilityBase = NULL;
struct GfxBase *GfxBase = NULL;

static void art(struct Window *w, LONG x0, LONG y0, LONG wd, LONG h)
{
    LONG x, y;
    for (y = y0; y < y0 + h; y++)
    {
        probe_s("    ");
        for (x = x0; x < x0 + wd; x++) probe_ch('0' + ReadPixel(w->RPort, x, y));
        probe_ch('\n');
    }
}

static UBYTE ev[200];
static int nev;
static BOOL can_disable;

static ULONG disp(register struct IClass *cl __asm("a0"), register Object *o __asm("a2"), register Msg m __asm("a1"))
{
    if ((m->MethodID == IM_DRAW || m->MethodID == IM_DRAWFRAME) && nev < 198)
    {
        ev[nev++] = (UBYTE)((struct Image *)o)->PlanePick;
        ev[nev++] = (UBYTE)(((struct impDraw *)m)->imp_State | (m->MethodID == IM_DRAWFRAME ? 0x80 : 0));
    }
    if (m->MethodID == OM_GET && ((struct opGet *)m)->opg_AttrID == IA_SupportsDisable && can_disable)
    {
        *((struct opGet *)m)->opg_Storage = TRUE;
        return TRUE;
    }
    return CallHookPkt(&cl->cl_Super->cl_Dispatcher, o, m);
}

static void flush(const char *what)
{
    static const char *st[] = { "normal", "selected", "disabled", "busy", "indeterminate", "inactivenormal", "inactiveselected", "inactivedisabled", "selecteddisabled" };
    int i;
    Delay(15);
    probe_s("  "); probe_s(what); probe_ch(':');
    for (i = 0; i < nev; i += 2) { probe_ch(' '); probe_ch(ev[i]); probe_ch('='); probe_s((ev[i + 1] & 0x7f) < 9 ? st[ev[i + 1] & 0x7f] : "?"); if (ev[i + 1] & 0x80) probe_s("/frame"); }
    probe_ch('\n');
    nev = 0;
}

int main(void)
{
    struct TagItem wt[] = { { WA_Left, 10 }, { WA_Top, 20 }, { WA_Width, 200 }, { WA_Height, 80 }, { WA_SizeGadget, TRUE }, { WA_SizeBRight, TRUE }, { WA_Gadgets, 0 }, { WA_Activate, TRUE }, { TAG_DONE } };
    struct TagItem w2[] = { { WA_Left, 250 }, { WA_Top, 20 }, { WA_Width, 100 }, { WA_Height, 50 }, { WA_Activate, TRUE }, { TAG_DONE } };
    struct TagItem id[] = { { IA_Width, 12 }, { IA_Height, 8 }, { TAG_DONE } };
    static const char names[] = "BIFTL";
    struct IClass *cl;
    struct Window *w, *o;
    struct Gadget *g[5], *prev;
    Object *im[5];
    int i, pass;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    UtilityBase = OpenLibrary((STRPTR)"utility.library", 39);
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    cl = MakeClass(NULL, (STRPTR)"imageclass", NULL, 0, 0);
    cl->cl_Dispatcher.h_Entry = (HOOKFUNC)disp;
    probe_s("B: button in the border, I: button inside, F: frbutton inside, T: toggle button in the border without GA_RightBorder, L: frbutton with a label\n");
    for (pass = 0; pass < 5; pass++)
    {
        prev = NULL;
        nev = 0;
        for (i = 0; i < 5; i++)
        {
            struct TagItem gt[] = { { GA_Image, 0 }, { GA_Top, i == 4 ? 20 : 15 + i * 12 }, { (i == 0 || i == 3) ? GA_RelRight : GA_Left, (i == 0 || i == 3) ? -14 : 30 }, { i == 0 ? GA_RightBorder : TAG_IGNORE, TRUE },
                                    { prev ? GA_Previous : TAG_IGNORE, (ULONG)prev }, { pass == 1 ? GA_Selected : pass >= 2 ? GA_Disabled : TAG_IGNORE, TRUE }, { pass == 4 ? GA_Selected : TAG_IGNORE, TRUE }, { i == 3 ? GA_ToggleSelect : TAG_IGNORE, TRUE }, { i == 4 ? GA_Text : TAG_IGNORE, (ULONG)"ab" }, { i == 4 ? GA_Left : TAG_IGNORE, 60 }, { GA_ID, i }, { TAG_DONE } };
            im[i] = NewObjectA(cl, NULL, id);
            ((struct Image *)im[i])->PlanePick = names[i];
            gt[0].ti_Data = (ULONG)im[i];
            g[i] = NewObjectA(NULL, (i == 2 || i == 4) ? (STRPTR)"frbuttonclass" : (STRPTR)"buttongclass", gt);
            prev = g[i];
        }
        P_SECTION(pass == 0 ? "normal" : pass == 1 ? "selected" : pass == 2 ? "disabled" : pass == 3 ? "disabled, the image can show that" : "disabled and selected, the image can show that");
        can_disable = pass > 2;
        wt[6].ti_Data = (ULONG)g[0];
        w = OpenWindowTagList(NULL, wt); flush("open");
        RefreshGList(g[0], w, NULL, 5); flush("refresh, active");
        if (pass == 2) { art(w, 184, 13, 16, 12); art(w, 28, 25, 20, 26); nev = 0; }
        probe_s("  flags"); for (i = 0; i < 5; i++) { probe_ch(' '); probe_hex(g[i]->Flags, 4); } probe_ch('\n');
        if (pass == 2) { OnGadget(g[0], w, NULL); flush("OnGadget"); OffGadget(g[0], w, NULL); flush("OffGadget"); }
        o = OpenWindowTagList(NULL, w2); flush("other window activated");
        RefreshGList(g[0], w, NULL, 5); flush("refresh, inactive");
        RefreshWindowFrame(w); flush("frame, inactive");
        ActivateWindow(w); flush("activated");
        RefreshWindowFrame(w); flush("frame, active");
        CloseWindow(o); CloseWindow(w); nev = 0;
        for (i = 0; i < 5; i++) { DisposeObject(g[i]); DisposeObject(im[i]); }
    }
    P_SECTION("disabled propgclass and strgclass gadgets, a plain gadgetclass one");
    for (i = 0; i < 3; i++)
    {
        static const char *cn[] = { "propgclass", "strgclass", "gadgetclass" };
        struct TagItem gt[] = { { GA_Left, 30 }, { GA_Top, 25 }, { GA_Width, 20 }, { GA_Height, 12 }, { GA_Disabled, TRUE }, { i == 0 ? PGA_Total : TAG_IGNORE, 10 }, { i == 0 ? PGA_Visible : TAG_IGNORE, 5 }, { i == 0 ? PGA_Freedom : TAG_IGNORE, FREEVERT }, { i == 0 ? PGA_NewLook : TAG_IGNORE, TRUE }, { TAG_DONE } };
        struct Gadget *x = NewObjectA(NULL, (STRPTR)cn[i], gt);
        probe_s("  "); probe_s(cn[i]); probe_ch('\n');
        if (!x) continue;
        wt[6].ti_Data = (ULONG)x;
        w = OpenWindowTagList(NULL, wt); Delay(15);
        art(w, 28, 23, 24, 16);
        CloseWindow(w); DisposeObject(x);
    }
    FreeClass(cl);
    P_SECTION("IA_SupportsDisable");
    {
        static const char *cn[] = { "imageclass", "frameiclass", "sysiclass", "itexticlass", "fillrectclass" };
        struct TagItem st[] = { { SYSIA_DrawInfo, 0 }, { SYSIA_Which, LEFTIMAGE }, { TAG_DONE } };
        struct Screen *s = LockPubScreen(NULL);
        st[0].ti_Data = (ULONG)GetScreenDrawInfo(s);
        for (i = 0; i < 5; i++)
        {
            Object *x = NewObjectA(NULL, (STRPTR)cn[i], i == 2 ? st : id);
            ULONG v = 0x55, r;
            probe_s("  "); probe_s(cn[i]);
            if (!x) { probe_s(" no object\n"); continue; }
            r = GetAttr(IA_SupportsDisable, x, &v);
            probe_ch(' '); probe_dec(r); probe_ch(' '); probe_dec(v); probe_ch('\n');
            DisposeObject(x);
        }
        FreeScreenDrawInfo(s, (struct DrawInfo *)st[0].ti_Data);
        UnlockPubScreen(NULL, s);
    }
    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary(UtilityBase);
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
