/*
 * Probe: which system gadgets a window gets and where the screen's
 * bitmaps are: NewWindow windows on custom screens (Fish 257 ColorTEST
 * has no depth and size gadgets on 3.1), and whether RastPort.BitMap and
 * RasInfo->BitMap are the BitMap inside the Screen (Fish 537 PaulCopy
 * takes a plane away from that one).
 */
#include <intuition/intuition.h>
#include <graphics/gfx.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static struct TextAttr topaz8 = { (STRPTR)"topaz.font", 8, 0, 0 };

static void maps(struct Screen *s)
{
    probe_s("  rp "); probe_s(s->RastPort.BitMap == &s->BitMap ? "embedded" : "other");
    probe_s(" rasinfo "); probe_s(s->ViewPort.RasInfo->BitMap == &s->BitMap ? "embedded" : "other");
    probe_s(" rp=rasinfo "); probe_dec(s->ViewPort.RasInfo->BitMap == s->RastPort.BitMap);
    probe_s(" planes equal "); probe_dec(s->BitMap.Planes[0] == s->RastPort.BitMap->Planes[0]);
    probe_s(" layerinfo rp "); probe_s(s->BarLayer && s->BarLayer->rp->BitMap == &s->BitMap ? "embedded" : "other");
    probe_ch('\n');
}

static void win(struct Screen *s, ULONG flags, WORD w, WORD h, WORD minw, WORD minh, WORD maxw, WORD maxh)
{
    struct NewWindow nw = { 0, 12, 0, 0, -1, -1, IDCMP_CLOSEWINDOW | IDCMP_GADGETDOWN | IDCMP_VANILLAKEY, 0, NULL, NULL,
                            (UBYTE *)"Title", NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
    struct Window *wi;
    struct Gadget *g;

    nw.Width = w; nw.Height = h; nw.Flags = flags; nw.Screen = s;
    nw.MinWidth = minw; nw.MinHeight = minh; nw.MaxWidth = maxw; nw.MaxHeight = maxh;
    wi = OpenWindow(&nw);
    probe_s("  "); probe_hex(flags, 8); probe_ch(' '); probe_dec(w); probe_ch('x'); probe_dec(h);
    probe_s(" min "); probe_dec(minw); probe_ch(','); probe_dec(minh);
    probe_s(" max "); probe_dec(maxw); probe_ch(','); probe_dec(maxh);
    if (!wi) { probe_s(" no window\n"); return; }
    probe_s(": flags "); probe_hex(wi->Flags & 0x0fffffff & ~WFLG_WINDOWACTIVE, 8);
    probe_s(" borders "); probe_dec(wi->BorderLeft); probe_ch(','); probe_dec(wi->BorderTop);
    probe_ch(','); probe_dec(wi->BorderRight); probe_ch(','); probe_dec(wi->BorderBottom);
    probe_s(" gadgets");
    for (g = wi->FirstGadget; g; g = g->NextGadget) { probe_ch(' '); probe_hex(g->GadgetType, 4); }
    probe_ch('\n');
    CloseWindow(wi);
}

static void screen(const char *name, WORD w, WORD h, WORD d, UWORD modes, struct TextAttr *ta)
{
    struct NewScreen ns = { 0, 0, 0, 0, 0, 0, 1, 0, CUSTOMSCREEN, NULL, (UBYTE *)"Screen", NULL, NULL };
    struct Screen *s;

    P_SECTION(name);
    ns.Width = w; ns.Height = h; ns.Depth = d; ns.ViewModes = modes; ns.Font = ta;
    s = OpenScreen(&ns);
    if (!s) { probe_s("  no screen\n"); return; }
    maps(s);
    win(s, 0x110f, w, 188, w, 188, w, 188);
    win(s, 0x110f, w, 188, 50, 50, w, 188);
    win(s, 0x110f, w, 188, 0, 0, 0, 0);
    win(s, 0x100f, w - 20, 188, w, 188, w, 188);
    win(s, 0x100f, w, 100, w, 188, w, 188);
    win(s, 0x100e, w, 188, w, 188, w, 188);
    CloseScreen(s);
}

int main(void)
{
    struct Screen *wb;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    wb = LockPubScreen(NULL);
    P_SECTION("Workbench");
    maps(wb);
    UnlockPubScreen(NULL, wb);
    screen("hires 4 planes topaz", 640, 200, 4, HIRES, &topaz8);
    screen("hires 2 planes", 640, 200, 2, HIRES, NULL);
    screen("lores 5 planes topaz", 320, 200, 5, 0, &topaz8);
    probe_flush();
    return 0;
}
