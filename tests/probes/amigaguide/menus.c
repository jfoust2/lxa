/*
 * Probe (Phase 254): the menus of the guide window and its size on other
 * screens.
 * rdd: time 200
 */
#define AG_INPUT
#include "ag.h"

static APTR h;

static void menu(int button_, int x, int y)
{
    struct InputEvent ie; struct IEPointerPixel pp;
    clear(&ie); pp.iepp_Screen = IntuitionBase->FirstScreen; pp.iepp_Position.X = x; pp.iepp_Position.Y = y;
    ie.ie_Class = IECLASS_NEWPOINTERPOS; ie.ie_SubClass = IESUBCLASS_PIXEL; ie.ie_Code = IECODE_NOBUTTON; ie.ie_EventAddress = (APTR)&pp; ie.ie_Qualifier = button_ < 0 ? IEQUALIFIER_RBUTTON : 0; send(&ie);
    if (button_ >= 0) { clear(&ie); ie.ie_Class = IECLASS_RAWMOUSE; ie.ie_Code = button_ ? IECODE_RBUTTON : IECODE_RBUTTON | IECODE_UP_PREFIX; ie.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE | (button_ ? IEQUALIFIER_RBUTTON : 0); send(&ie); }
}
static void pick(const char *what, int m, int i)
{
    struct Window *w = guide_window(); struct Menu *mn; struct MenuItem *it; int k;
    if (!w || !(mn = w->MenuStrip)) { probe_s("no menu\n"); return; }
    for (k = 0; k < m; k++) mn = mn->NextMenu;
    for (it = mn->FirstItem, k = 0; k < i; k++) it = it->NextItem;
    menu(0, mn->LeftEdge + 10, 4); menu(1, mn->LeftEdge + 10, 4); menu(-1, mn->LeftEdge + 12, 4); menu(-1, mn->LeftEdge + it->LeftEdge + 20, w->WScreen->BarHeight + 2 + it->TopEdge + 4); menu(0, mn->LeftEdge + it->LeftEdge + 20, w->WScreen->BarHeight + 2 + it->TopEdge + 4);
    Delay(40); state(what);
}

int main(void)
{
    static const struct { int w, h; ULONG id; } s[] = { { 320, 256, 0 }, { 320, 200, 0 }, { 400, 256, 0 }, { 640, 200, 0x8000 }, { 640, 512, 0x8004 }, { 700, 300, 0x8000 }, { 1000, 400, 0x8000 }, { 500, 256, 0x8000 }, { 310, 256, 0 } };
    struct NewAmigaGuide n = { 0 }; int i;

    begin(); input_open();
    n.nag_Name = (STRPTR)"RAM:t.guide"; n.nag_BaseName = (STRPTR)"AGTest";
    h = OpenAmigaGuideAsyncA(&n, NULL); msgs(h, "opened", 60);
    SendAmigaGuideCmdA(h, (STRPTR)"LINK two", NULL); Delay(60); state("open");
    pick("minimize", 2, 0); pick("maximize", 2, 2); pick("normal", 2, 1); pick("minimize", 2, 0); pick("normal", 2, 1);
    { struct Window *w = guide_window(); MoveWindow(w, 20, 20); SizeWindow(w, -200, -100); Delay(30); state("sized"); SizeWindow(w, 100, 100); Delay(30); }
    SizeWindow(guide_window(), -100, -100); Delay(30); state("moved and sized"); pick("maximize", 2, 2); pick("normal", 2, 1);
    pick("save as defaults", 3, 0);
    { BPTR l = Lock((STRPTR)"ENVARC:", ACCESS_READ); static struct FileInfoBlock __attribute__((aligned(4))) f; if (l && Examine(l, &f)) while (ExNext(l, &f)) { probe_s("  ENVARC: "); probe_s((char *)f.fib_FileName); probe_ch(' '); probe_dec(f.fib_DirEntryType); probe_ch('\n'); }
      if (l) UnLock(l);
      if ((l = Lock((STRPTR)"ENVARC:AmigaGuide", ACCESS_READ)) && Examine(l, &f)) while (ExNext(l, &f)) { char p[80] = "ENVARC:AmigaGuide"; static UBYTE b[400]; BPTR fh; LONG k; AddPart((STRPTR)p, (STRPTR)f.fib_FileName, 80); probe_s("  "); probe_s(p); fh = Open((STRPTR)p, MODE_OLDFILE); k = Read(fh, b, 400); Close(fh); P_BYTES("", b, k); }
      if ((l = Lock((STRPTR)"ENV:AmigaGuide", ACCESS_READ))) probe_s("  also in ENV:\n"); }
    CloseAmigaGuide(h);
    h = OpenAmigaGuideAsyncA(&n, NULL); Delay(40); SendAmigaGuideCmdA(h, (STRPTR)"LINK two", NULL); Delay(60); state("opened again"); CloseAmigaGuide(h);
    for (i = 0; i < 9; i++)
    {
        struct TagItem st[] = { { SA_Width, s[i].w }, { SA_Height, s[i].h }, { SA_DisplayID, s[i].id }, { SA_Depth, 2 }, { SA_Title, (ULONG)"S" }, { TAG_DONE } };
        struct Screen *sc = OpenScreenTagList(NULL, st);
        if (!sc) continue;
        n.nag_Screen = sc; h = OpenAmigaGuideAsyncA(&n, NULL); Delay(30); SendAmigaGuideCmdA(h, (STRPTR)"LINK two", NULL); Delay(50);
        probe_dec(s[i].w); probe_ch('x'); probe_dec(s[i].h); state(" screen");
        { struct Window *w = guide_window(); struct Gadget *g; if (w) { probe_s("  borders "); probe_dec(w->BorderLeft); probe_ch(' '); probe_dec(w->BorderTop); probe_ch(' '); probe_dec(w->BorderRight); probe_ch(' '); probe_dec(w->BorderBottom); probe_ch('\n');
            if (s[i].w < 640 && s[i].w > 310) for (g = w->FirstGadget; g; g = g->NextGadget) { probe_s("    "); probe_dec(g->LeftEdge); probe_ch(','); probe_dec(g->TopEdge); probe_ch(' '); probe_dec(g->Width); probe_ch('x'); probe_dec(g->Height); probe_ch('\n'); } } }
        CloseAmigaGuide(h); CloseScreen(sc);
    }
    return 0;
}
