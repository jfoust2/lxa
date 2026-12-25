/*
 * Probe: the file requester's window, gadgets and menu for several sizes,
 * options and button texts, and the columns of its list for names and sizes
 * of different lengths.
 */
#include "aslprobe.h"

static void lines(struct Window *w, int n, int cols)
{
    char o[90];
    int i, pen, bg;

    for (i = 0; i < n; i++)
        if (readline(w, 12, 15 + 9 * i, cols, o, &pen, &bg)) {
            probe_s("  "); num(pen); num(bg); probe_ch('|'); str(o); probe_s("|\n");
        }
}

static void layout(const char *name, BOOL menu)
{
    struct Window *w = open_requester();
    struct Gadget *g;

    P_SECTION(name);
    probe_s("window ["); str((char *)w->Title); probe_s("] ");
    num(w->LeftEdge); num(w->TopEdge); num(w->Width); num(w->Height);
    probe_s("min "); num(w->MinWidth); num(w->MinHeight);
    probe_s("max "); num((UWORD)w->MaxWidth); num((UWORD)w->MaxHeight); probe_ch('\n');
    for (g = w->FirstGadget; g; g = g->NextGadget) {
        if (g->GadgetType & GTYP_SYSTYPEMASK || g->Width == 0)
            continue;
        probe_s("gadget "); num(g->GadgetID); num(g->LeftEdge); num(g->TopEdge); num(g->Width); num(g->Height);
        probe_hex(g->Flags, 4); probe_ch(' ');
        probe_hex(g->Activation & ~GACT_ACTIVEGADGET, 4); probe_ch(' '); probe_hex(g->GadgetType, 4);
        if ((g->GadgetType & GTYP_GTYPEMASK) == GTYP_STRGADGET) {
            struct StringInfo *si = (struct StringInfo *)g->SpecialInfo;
            struct IntuiText *t = g->GadgetText;

            probe_s(" ["); str((char *)si->Buffer); probe_s("] max "); num(si->MaxChars);
            probe_ch('\''); str((char *)t->IText); probe_s("' at "); num(t->LeftEdge); num(t->TopEdge);
        }
        if ((g->GadgetType & GTYP_GTYPEMASK) == GTYP_PROPGADGET) {
            struct PropInfo *pi = (struct PropInfo *)g->SpecialInfo;

            probe_s(" pot "); num(pi->VertPot); probe_s("body "); num(pi->VertBody);
        }
        probe_ch('\n');
    }
    if (menu && w->MenuStrip) {
        struct MenuItem *it;

        probe_s("menu ["); str((char *)w->MenuStrip->MenuName); probe_s("]\n");
        for (it = w->MenuStrip->FirstItem; it; it = it->NextItem) {
            probe_s("  "); str(it->Flags & ITEMTEXT ? (char *)((struct IntuiText *)it->ItemFill)->IText : "----");
            probe_ch(' '); probe_ch(it->Flags & COMMSEQ ? it->Command : '-'); probe_ch(' ');
            probe_hex(it->Flags, 4); probe_ch(' ');
            num(it->LeftEdge); num(it->TopEdge); num(it->Width); num(it->Height); probe_ch('\n');
        }
    }
    lines(w, 3, 34);
    close_requester();
}

static void size(WORD width, WORD height)
{
    tag(ASLFR_InitialWidth, width);
    tag(ASLFR_InitialHeight, height);
}

/* one file of this name length and size */
static void column(int namelen, LONG bytes)
{
    struct Window *w;
    char p[60];

    strcpy(p, "RAM:aslc/");
    strncat(p, "abcdefghijklmnopqrstuvwxyzABCDEF", namelen);
    file(p, bytes, 5000);
    tag(ASLFR_InitialDrawer, (ULONG)"RAM:aslc");
    size(640, 120);
    w = open_requester();
    lines(w, 1, 70);
    close_requester();
    DeleteFile(p);
}

int main(void)
{
    static const char *drawer_a = "RAM:aslt";

    if (!init())
        return 20;
    setup();

    P_SECTION("AllocAslRequest");
    fr = AllocAslRequest(ASL_FileRequest, NULL);
    num(fr->fr_LeftEdge); num(fr->fr_TopEdge); num(fr->fr_Width); num(fr->fr_Height);
    probe_ch('['); str((char *)fr->fr_File); probe_s("] ["); str((char *)fr->fr_Drawer); probe_s("] [");
    str((char *)fr->fr_Pattern); probe_s("] "); num(fr->fr_NumArgs); probe_ch('\n');
    FreeAslRequest(fr);

    tag(ASLFR_InitialDrawer, (ULONG)drawer_a);
    layout("default", TRUE);
    tag(ASLFR_InitialDrawer, (ULONG)drawer_a); tag(ASLFR_InitialFile, (ULONG)"alpha"); size(400, 200);
    tag(ASLFR_InitialLeftEdge, 50); tag(ASLFR_InitialTopEdge, 5);
    layout("400x200 at 50,5, a file", FALSE);
    tag(ASLFR_InitialDrawer, (ULONG)drawer_a); tag(ASLFR_DoPatterns, TRUE); tag(ASLFR_InitialPattern, (ULONG)"#?.c");
    layout("pattern", FALSE);
    tag(ASLFR_InitialDrawer, (ULONG)drawer_a); tag(ASLFR_DrawersOnly, TRUE);
    layout("drawers only", FALSE);
    tag(ASLFR_InitialDrawer, (ULONG)drawer_a); tag(ASLFR_DrawersOnly, TRUE); tag(ASLFR_DoPatterns, TRUE);
    layout("drawers only, pattern", FALSE);
    tag(ASLFR_InitialDrawer, (ULONG)drawer_a); tag(ASLFR_DoSaveMode, TRUE);
    layout("save mode", FALSE);
    tag(ASLFR_InitialDrawer, (ULONG)"RAM:aslm"); tag(ASLFR_DoMultiSelect, TRUE);
    layout("30 files", FALSE);
    tag(ASLFR_InitialDrawer, (ULONG)drawer_a); size(10, 10);
    layout("smallest", FALSE);
    tag(ASLFR_InitialDrawer, (ULONG)drawer_a); size(10, 10); tag(ASLFR_DoPatterns, TRUE);
    layout("smallest, pattern", FALSE);
    tag(ASLFR_InitialDrawer, (ULONG)drawer_a); size(10, 10); tag(ASLFR_DrawersOnly, TRUE);
    layout("smallest, drawers only", FALSE);
    tag(ASLFR_InitialDrawer, (ULONG)drawer_a); tag(ASLFR_TitleText, (ULONG)"My title");
    tag(ASLFR_PositiveText, (ULONG)"Load it now"); tag(ASLFR_NegativeText, (ULONG)"No");
    layout("other texts", TRUE);
    tag(ASLFR_InitialDrawer, (ULONG)drawer_a); size(10, 10); tag(ASLFR_PositiveText, (ULONG)"Load it now");
    layout("smallest, long button", FALSE);

    P_SECTION("columns");
    drawer("RAM:aslc");
    column(1, 7);
    column(10, 999);
    column(11, 1000);
    column(20, 99999);
    column(30, 0);
    column(4, 100000);
    column(4, 1000000);

    probe_flush();
    return 0;
}
