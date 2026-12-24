/*
 * Probe: system requesters whose text is wider than the screen.  Fish 40
 * SpriteEd calls AutoRequest() with 38 characters at LeftEdge 3 on a 320
 * pixel screen: 3.1 shows the requester as wide as the screen; lxa could
 * not open it and answered TRUE.  Prints the window, its gadgets and the
 * column range of the body text.  Then a program's own Window.ExtData and
 * Screen.ExtData: Intuition leaves them alone (Fish 514 TLog keeps a
 * pointer in Screen.ExtData).
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

static char text[80];
static struct IntuiText body2 = { 1, 0, JAM1, 3, 14, NULL, (UBYTE *)"second line", NULL };
static struct IntuiText body = { 1, 0, JAM1, 3, 4, NULL, (UBYTE *)text, &body2 };
static struct IntuiText pos = { 1, 0, JAM1, 6, 3, NULL, (UBYTE *)"Continue", NULL };
static struct IntuiText neg = { 1, 0, JAM1, 6, 3, NULL, (UBYTE *)"Cancel", NULL };

static void one(struct Window *ref, WORD chars, STRPTR easy, STRPTR title)
{
    struct Window *w;
    struct EasyStruct es;
    struct Gadget *g;
    WORD i, x, y, x0 = -1, x1 = -1;

    for (i = 0; i < chars; i++)
        text[i] = 'M';
    text[chars] = 0;
    es.es_StructSize = sizeof(es); es.es_Flags = 0; es.es_Title = title;
    es.es_TextFormat = (UBYTE *)text; es.es_GadgetFormat = easy;
    if (easy)
        w = BuildEasyRequestArgs(ref, &es, 0, NULL);
    else
        w = BuildSysRequest(ref, &body, &pos, &neg, 0, 320, 60);
    probe_dec(chars); probe_s(" characters: ");
    if (!w || w == (struct Window *)1) {
        probe_s("no window, result "); probe_dec((LONG)w); probe_ch('\n');
        return;
    }
    probe_s("window "); probe_dec(w->LeftEdge); probe_ch(','); probe_dec(w->TopEdge); probe_ch(' ');
    probe_dec(w->Width); probe_ch('x'); probe_dec(w->Height);
    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (!(g->GadgetType & GTYP_SYSGADGET) && g->Width > 0) {
            probe_s(" gadget "); probe_dec(g->LeftEdge); probe_ch(','); probe_dec(g->TopEdge); probe_ch(' ');
            probe_dec(g->Width); probe_ch('x'); probe_dec(g->Height);
        }
    /* the body text: pen 1 inside the frame */
    for (y = 14; y < 32; y++)
        for (x = 9; x < w->Width - 9; x++)
            if (ReadPixel(w->RPort, x, y) == 1) {
                if (x0 < 0 || x < x0) x0 = x;
                if (x > x1) x1 = x;
            }
    probe_s(" ink "); probe_dec(x0); probe_s(".."); probe_dec(x1); probe_ch('\n');
    FreeSysRequest(w);
}

int main(void)
{
    static const WORD lens[] = { 10, 30, 32, 33, 34, 35, 36, 38, 40, 44, 60 };
    static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct Screen *s;
    struct Window *w;
    WORD i;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    if (!IntuitionBase || !GfxBase)
        return 20;
    s = OpenScreenTags(NULL, SA_Width, 320, SA_Height, 200, SA_Depth, 2, SA_Font, (ULONG)&ta,
                       SA_Title, (ULONG)"narrow", TAG_END);
    if (!s)
        return 20;
    w = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Left, 0, WA_Top, 0, WA_Width, 320, WA_Height, 200,
                       WA_Flags, WFLG_BORDERLESS | WFLG_BACKDROP, TAG_END);
    if (!w)
        return 20;
    P_SECTION("requesters on a 320 pixel screen");
    for (i = 0; i < 11; i++)
        one(w, lens[i], NULL, NULL);
    P_SECTION("EasyRequests on a 320 pixel screen");
    for (i = 0; i < 11; i++)
        one(w, lens[i], (STRPTR)"Continue|Cancel", NULL);
    one(w, 4, (STRPTR)"OK", NULL);
    one(w, 4, (STRPTR)"One|Two|Three", NULL);
    one(w, 4, (STRPTR)"OK", (STRPTR)"A title of 22 letters.");

    /* the default title does not widen the requester, one of the caller's
     * or the reference window's? */
    one(NULL, 4, (STRPTR)"OK", NULL);
    {
        static const WORD disp[] = { 640, 640, 320 };
        static const char *names[] = { "hires", "hires, reference window with a title", "lores, reference window with a title" };
        struct Screen *s2;
        struct Window *w2;
        WORD k;

        for (k = 0; k < 3; k++) {
            P_SECTION(names[k]);
            s2 = OpenScreenTags(NULL, SA_Width, disp[k], SA_Height, 200, SA_Depth, 2, SA_Font, (ULONG)&ta,
                                SA_DisplayID, disp[k] == 640 ? 0x8000 : 0, SA_Title, (ULONG)"s2", TAG_END);
            if (!s2)
                return 20;
            w2 = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s2, WA_Left, 0, WA_Top, 0, WA_Width, disp[k],
                                WA_Height, 200, WA_Flags, WFLG_BORDERLESS | WFLG_BACKDROP,
                                k ? WA_Title : TAG_IGNORE, (ULONG)"Reference window!", TAG_END);
            if (!w2)
                return 20;
            one(w2, 4, NULL, NULL);
            one(w2, 4, (STRPTR)"OK", NULL);
            one(w2, 4, (STRPTR)"OK", (STRPTR)"Title");
            one(w2, 4, (STRPTR)"OK", (STRPTR)"A title of 22 letters.");
            one(w2, 30, (STRPTR)"OK", (STRPTR)"A title of 22 letters.");
            one(w2, 76, (STRPTR)"Continue|Cancel", NULL);
            one(w2, 76, NULL, NULL);
            CloseWindow(w2);
            CloseScreen(s2);
        }
    }

    P_SECTION("ExtData");
    probe_s("window "); probe_s(w->ExtData ? "set" : "NULL");
    probe_s(" screen "); probe_s(s->ExtData ? "set" : "NULL"); probe_ch('\n');
    w->ExtData = (UBYTE *)text;
    s->ExtData = (UBYTE *)text;
    ZipWindow(w);
    Delay(5);
    probe_s("after ZipWindow: ours "); probe_dec(w->ExtData == (UBYTE *)text && s->ExtData == (UBYTE *)text);
    probe_ch('\n');
    CloseWindow(w);
    CloseScreen(s);
    probe_s("closed\n");
    probe_flush();
    return 0;
}
