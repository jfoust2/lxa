/*
 * Probe: the font requester's window, gadgets, menu and picture (the pens as
 * a checksum) for several sizes, options, texts and fonts.
 *
 * rdd: time 400
 */
#ifndef DUMP
#define DUMP 0
#endif
#include "aslfonts.h"
#include <clib/diskfont_protos.h>

struct Library *DiskfontBase;

static void gadgets(struct Window *w)
{
    struct Gadget *g;

    for (g = w->FirstGadget; g; g = g->NextGadget) {
        if (g->GadgetType & GTYP_SYSTYPEMASK)
            continue;
        probe_s("gadget "); num(g->GadgetID); num(g->LeftEdge); num(g->TopEdge); num(g->Width); num(g->Height);
        probe_hex(g->Flags, 4); probe_ch(' ');
        probe_hex(g->Activation & ~GACT_ACTIVEGADGET, 4); probe_ch(' '); probe_hex(g->GadgetType, 4);
        if ((g->GadgetType & GTYP_GTYPEMASK) == GTYP_STRGADGET) {
            struct StringInfo *si = (struct StringInfo *)g->SpecialInfo;

            probe_s(" ["); str((char *)si->Buffer); probe_s("] max "); num(si->MaxChars);
        }
        if ((g->GadgetType & GTYP_GTYPEMASK) == GTYP_PROPGADGET) {
            struct PropInfo *pi = (struct PropInfo *)g->SpecialInfo;

            probe_s(" pot "); num(pi->VertPot); probe_s("body "); num(pi->VertBody);
        }
        if (g->GadgetText && (g->GadgetType & GTYP_GTYPEMASK) != GTYP_CUSTOMGADGET && !(g->Flags & GFLG_LABELMASK)) {
            struct IntuiText *t = g->GadgetText;

            probe_s(" '"); str((char *)t->IText); probe_s("' at "); num(t->LeftEdge); num(t->TopEdge);
        }
        probe_ch('\n');
    }
}

static int count;

static void layout(const char *name, BOOL menu)
{
    struct Window *w = open_requester();
    static char path[] = "PROG:l00";

    P_SECTION(name);
    if (answer >= 0) {
        probe_s("no window, answer "); num(answer); probe_ch('\n');
        cancel(w);
        return;
    }
    probe_s("window ["); str((char *)w->Title); probe_s("] ");
    num(w->LeftEdge); num(w->TopEdge); num(w->Width); num(w->Height);
    probe_s("min "); num(w->MinWidth); num(w->MinHeight);
    probe_s("max "); num((UWORD)w->MaxWidth); num((UWORD)w->MaxHeight); probe_ch('\n');
    gadgets(w);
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
    path[6] = '0' + count / 10;
    path[7] = '0' + count++ % 10;
    probe_s("pens "); probe_hex(pens(w, DUMP ? path : NULL), 8); probe_ch('\n');
    cancel(w);
}

static void size(WORD width, WORD height)
{
    tag(ASLFO_InitialWidth, width);
    tag(ASLFO_InitialHeight, height);
}

static void options(ULONG flags)
{
    if (flags & FOF_DOFRONTPEN)
        tag(ASLFO_DoFrontPen, TRUE);
    if (flags & FOF_DOBACKPEN)
        tag(ASLFO_DoBackPen, TRUE);
    if (flags & FOF_DOSTYLE)
        tag(ASLFO_DoStyle, TRUE);
    if (flags & FOF_DODRAWMODE)
        tag(ASLFO_DoDrawMode, TRUE);
}

int main(void)
{
    static struct TextAttr birch = { (STRPTR)"birch.font", 14, 0, 0 }, t9 = { (STRPTR)"topaz.font", 9, 0, 0 },
                           wide = { (STRPTR)"wide.font", 8, 0, 0 };
    static const UBYTE sizes[] = { 8, 11, 0 };
    static const UBYTE maxpens[] = { 1, 5, 6, 8, 12, 17, 32, 64 };
    struct Screen *scr;
    static STRPTR modes[] = { (STRPTR)"Drawing", (STRPTR)"JAM number one", (STRPTR)"JAM2", (STRPTR)"Other", NULL };
    static UWORD no_pens[] = { 0xffff };
    static UBYTE table[] = { 3, 1, 0, 2 };
    static char title[24];
    ULONG f;

    if (!init())
        return 20;
    fonts();
    family("wide", 10, sizes);
    DiskfontBase = OpenLibrary("diskfont.library", 36);
    OpenDiskFont(&birch);
    OpenDiskFont(&wide);
    wide.ta_YSize = 11;
    OpenDiskFont(&wide);
    reqtype = ASL_FontRequest;

    P_SECTION("AllocAslRequest");
    fr = AllocAslRequest(ASL_FontRequest, NULL);
    num(fo->fo_LeftEdge); num(fo->fo_TopEdge); num(fo->fo_Width); num(fo->fo_Height);
    probe_ch('['); str((char *)fo->fo_Attr.ta_Name); probe_s("] ");
    num(fo->fo_Attr.ta_YSize); num(fo->fo_Attr.ta_Style); num(fo->fo_Attr.ta_Flags);
    num(fo->fo_FrontPen); num(fo->fo_BackPen); num(fo->fo_DrawMode);
    probe_ch('['); str((char *)fo->fo_TAttr.tta_Name); probe_s("] ");
    num(fo->fo_TAttr.tta_YSize); num(fo->fo_TAttr.tta_Style); num(fo->fo_TAttr.tta_Flags); probe_ch('\n');
    FreeAslRequest(fr);

    layout("default", TRUE);
    /* every combination of front pen, back pen, style and draw mode */
    for (f = 1; f < 16; f++) {
        strcpy(title, "options 0");
        title[8] = "0123456789abcdef"[f];
        options(f);
        layout(title, FALSE);
        if (f == 1 || f == 3 || f == 4 || f == 5 || f == 8 || f == 12 || f == 15) {
            strcat(title, " smallest");
            options(f); size(10, 10);
            layout(title, FALSE);
        }
        if (f == 1 || f == 4 || f == 5 || f == 8 || f == 12 || f == 15) {
            title[9] = 0; strcat(title, " 520x230");
            options(f); size(520, 230);
            layout(title, FALSE);
        }
    }
    size(10, 10);
    layout("smallest", FALSE);
    size(640, 256);
    layout("largest", FALSE);
    size(301, 177); options(15);
    layout("301x177", FALSE);
    size(402, 199); options(15);
    layout("402x199", FALSE);
    tag(ASLFO_TitleText, (ULONG)"My title"); tag(ASLFO_PositiveText, (ULONG)"Take this font now");
    tag(ASLFO_NegativeText, (ULONG)"No");
    layout("other texts", TRUE);
    tag(ASLFO_PositiveText, (ULONG)"Take this font now"); tag(ASLFO_NegativeText, (ULONG)"No"); size(10, 10);
    layout("other texts, smallest", FALSE);
    tag(ASLFO_ModeList, (ULONG)modes); options(8);
    layout("mode list", FALSE);
    tag(ASLFO_ModeList, (ULONG)modes); options(15); size(10, 10);
    layout("mode list, smallest", FALSE);
    tag(ASLFO_MaxFrontPen, 2); tag(ASLFO_MaxBackPen, 3); options(15);
    layout("2 and 3 pens", FALSE);
    tag(ASLFO_FrontPens, (ULONG)table); tag(ASLFO_BackPens, (ULONG)table); options(15);
    tag(ASLFO_InitialFrontPen, 3); tag(ASLFO_InitialBackPen, 2); tag(ASLFO_InitialDrawMode, 1);
    layout("pen tables", FALSE);
    tag(ASLFO_InitialName, (ULONG)"birch.font"); tag(ASLFO_InitialSize, 14); tag(ASLFO_InitialStyle, FSF_BOLD | FSF_ITALIC);
    tag(ASLFO_InitialFrontPen, 2); tag(ASLFO_InitialBackPen, 3); tag(ASLFO_InitialDrawMode, 1); options(15);
    layout("birch 14, bold italic, pens 2 and 3", FALSE);
    tag(ASLFO_InitialName, (ULONG)"Elm_tree_with_long_name.font"); tag(ASLFO_InitialSize, 30);
    tag(ASLFO_InitialStyle, FSF_UNDERLINED);
    layout("Elm 30, underlined, no gadgets", FALSE);
    tag(ASLFO_InitialName, (ULONG)"nosuch.font"); tag(ASLFO_InitialSize, 13); options(15);
    layout("unknown font", FALSE);
    tag(ASLFO_TextAttr, (ULONG)&t9); options(15);
    layout("requester in topaz 9", TRUE);
    tag(ASLFO_TextAttr, (ULONG)&t9); options(15); size(10, 10);
    layout("requester in topaz 9, smallest", FALSE);
    tag(ASLFO_TextAttr, (ULONG)&birch); options(15); size(500, 230);
    layout("requester in birch 14", FALSE);
    tag(ASLFO_TextAttr, (ULONG)&birch);
    layout("requester in birch 14, no gadgets", FALSE);
    tag(ASLFO_TextAttr, (ULONG)&birch); options(15); size(10, 10);
    layout("requester in birch 14, smallest", FALSE);

    tag(ASLFO_TextAttr, (ULONG)&wide); size(500, 230); options(15);
    layout("requester in wide 11", FALSE);
    tag(ASLFO_TextAttr, (ULONG)&wide); options(4);
    layout("requester in wide 11, style, too narrow", FALSE);
    wide.ta_YSize = 8;
    tag(ASLFO_TextAttr, (ULONG)&wide); size(10, 10); options(4);
    layout("requester in wide 8, style, smallest", FALSE);
    tag(ASLFO_TextAttr, (ULONG)&wide); size(10, 10); options(8);
    layout("requester in wide 8, mode, smallest", FALSE);

    /* more colours */
    scr = OpenScreenTags(NULL, SA_Depth, 5, SA_DisplayID, 0x8000, SA_Pens, (ULONG)no_pens,
                         SA_Title, (ULONG)"32 colors", TAG_DONE);
    if (scr) {
        for (f = 0; f < sizeof(maxpens); f++) {
            tag(ASLFO_Screen, (ULONG)scr);
            tag(ASLFO_MaxFrontPen, maxpens[f]); tag(ASLFO_MaxBackPen, maxpens[f]); options(3);
            strcpy(title, "32 colors, max 00");
            title[15] = '0' + maxpens[f] / 10; title[16] = '0' + maxpens[f] % 10;
            layout(title, FALSE);
        }
        tag(ASLFO_Screen, (ULONG)scr); options(15);
        layout("32 colors", FALSE);
        CloseScreen(scr);
    }

    fonts_done();
    probe_flush();
    return 0;
}
