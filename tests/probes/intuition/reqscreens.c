/*
 * Probe: system requesters on screens of other shapes than hires - lores,
 * interlaced, superhires, with old and new look: the window, its gadgets
 * and the pens as a checksum (Fish 599 MoG asks on a hires interlaced
 * screen; the frame is thicker there).
 */
#include <exec/memory.h>
#include <graphics/text.h>
#include <graphics/modeid.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "idump.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static void show(const char *what, struct Window *w)
{
    struct Gadget *g;
    ULONG h = 5381;
    WORD x, y;

    probe_s(what);
    if (!w || (ULONG)w == 1) {
        probe_s(" none\n");
        return;
    }
    ps_box(w->LeftEdge, w->TopEdge, w->Width, w->Height);
    for (y = 0; y < w->Height; y++)
        for (x = 0; x < w->Width; x += (y & 1) + 1)
            h = h * 33 + ReadPixel(w->RPort, x, y);
    probe_ch(' '); probe_hex(h, 8); probe_ch('\n');
    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (!(g->GadgetType & GTYP_SYSTYPEMASK)) {
            probe_s("  gadget"); ps_box(g->LeftEdge, g->TopEdge, g->Width, g->Height); probe_ch('\n');
        }
    FreeSysRequest(w);
}

static void screen(const char *name, ULONG id, WORD width, WORD height, BOOL newlook)
{
    static UWORD pens[] = { 0xffff };
    static struct EasyStruct one = { sizeof(struct EasyStruct), 0, (UBYTE *)"T", (UBYTE *)"One line", (UBYTE *)"OK" };
    static struct EasyStruct two = { sizeof(struct EasyStruct), 0, (UBYTE *)"Title", (UBYTE *)"Two lines\nof text", (UBYTE *)"A|B|C" };
    struct IntuiText b2 = { 0, 1, JAM2, 6, 18, NULL, (UBYTE *)"second line", NULL };
    struct IntuiText b1 = { 0, 1, JAM2, 6, 8, NULL, (UBYTE *)"body", &b2 };
    struct IntuiText p = { 0, 1, JAM2, 6, 3, NULL, (UBYTE *)"Yes", NULL };
    struct IntuiText n = { 0, 1, JAM2, 6, 3, NULL, (UBYTE *)"No", NULL };
    struct Screen *s;
    struct Window *w;

    P_SECTION(name);
    s = OpenScreenTags(NULL, SA_DisplayID, id, SA_Width, width, SA_Height, height, SA_Depth, 2, SA_Title, (ULONG)"S",
                       newlook ? SA_Pens : TAG_IGNORE, (ULONG)pens, TAG_DONE);
    if (!s) {
        probe_s("no screen\n");
        return;
    }
    w = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Left, 0, WA_Top, 50, WA_Width, 100, WA_Height, 30, TAG_DONE);
    show("easy 1", BuildEasyRequestArgs(w, &one, 0, NULL));
    show("easy 2", BuildEasyRequestArgs(w, &two, 0, NULL));
    show("sys", BuildSysRequest(w, &b1, &p, &n, 0, 200, 60));
    CloseWindow(w);
    CloseScreen(s);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    screen("hires", HIRES_KEY, 640, 200, TRUE);
    screen("lores", LORES_KEY, 320, 200, TRUE);
    screen("hires lace", HIRESLACE_KEY, 640, 400, TRUE);
    screen("lores lace", LORESLACE_KEY, 320, 400, TRUE);
    screen("superhires", SUPER_KEY, 1280, 200, TRUE);
    screen("hires old look", HIRES_KEY, 640, 200, FALSE);
    screen("lores old look", LORES_KEY, 320, 200, FALSE);
    screen("hires lace old look", HIRESLACE_KEY, 640, 400, FALSE);
    probe_flush();
    return 0;
}
