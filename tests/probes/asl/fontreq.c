/*
 * Probe: what the font requester does with clicks, keys, menu items and
 * tags, and what it returns.
 *
 * rdd: time 400
 */
#ifndef PART
#define PART 1
#endif
#include "aslfonts.h"

static struct Window *w;

static struct Gadget *gadget(UWORD id, UWORD type)
{
    struct Gadget *g;

    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (!(g->GadgetType & GTYP_SYSTYPEMASK) && g->GadgetID == id && g->Width &&
            (g->GadgetType & GTYP_GTYPEMASK) == type)
            return g;
    return NULL;
}

/* the rows of a list as text, the selected one marked */
static void list(UWORD id, int cols)
{
    struct Gadget *g = gadget(id, GTYP_BOOLGADGET);
    char o[40];
    int i, pen, bg;

    for (i = 0; i < g->Height / 9; i++)
        if (readline(w, g->LeftEdge + 2, g->TopEdge + 1 + 9 * i, cols, o, &pen, &bg) || bg) {
            if (bg)
                probe_ch('>');
            str(o); probe_ch(' ');
        }
}

static void state(const char *what)
{
    struct Gadget *g;
    ULONG h = 5381;
    int x, y;

    Delay(35);
    str(what); probe_s(": ");
    if (answer >= 0) {
        probe_s("closed\n");
        return;
    }
    probe_ch('['); str((char *)((struct StringInfo *)gadget(4, GTYP_STRGADGET)->SpecialInfo)->Buffer);
    probe_s("] ["); str((char *)((struct StringInfo *)gadget(6, GTYP_STRGADGET)->SpecialInfo)->Buffer); probe_s("] ");
    list(3, 12); probe_s("/ "); list(5, 3);
    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (!(g->GadgetType & GTYP_SYSTYPEMASK) && g->GadgetID >= 7 && g->GadgetID <= 10)
            probe_ch(g->Flags & GFLG_SELECTED ? "PBIU"[g->GadgetID - 7] : '-');
    /* the sample */
    for (g = w->FirstGadget; g; g = g->NextGadget)
        if (!g->GadgetID && g->Width && !(g->GadgetType & GTYP_SYSTYPEMASK))
            for (y = 0; y < g->Height; y++)
                for (x = 0; x < g->Width; x++)
                    h = h * 33 + ReadPixel(w->RPort, g->LeftEdge + x, g->TopEdge + y);
    probe_ch(' '); probe_hex(h, 8);
    if (gadget(4, GTYP_STRGADGET)->Flags & GFLG_SELECTED)
        probe_s(" NAME");
    if (gadget(6, GTYP_STRGADGET)->Flags & GFLG_SELECTED)
        probe_s(" SIZE");
    probe_ch('\n');
}

static void begin(const char *name)
{
    P_SECTION(name);
    reqtype = ASL_FontRequest;
    w = open_requester();
    state("open");
}

static void result(void)
{
    int i;

    for (i = 0; i < 30 && answer < 0; i++)
        Delay(2);
    probe_s("answer "); num(answer);
    if (answer < 0) {
        hit(w, 2);
        for (i = 0; i < 100 && answer < 0; i++)
            Delay(2);
        probe_s("(cancelled) ");
    }
    probe_ch('['); str((char *)fo->fo_Attr.ta_Name); probe_s("] ");
    num(fo->fo_Attr.ta_YSize); num(fo->fo_Attr.ta_Style); num(fo->fo_Attr.ta_Flags);
    probe_s("pens "); num(fo->fo_FrontPen); num(fo->fo_BackPen); num(fo->fo_DrawMode);
    probe_ch('['); str((char *)fo->fo_TAttr.tta_Name); probe_s("] ");
    num(fo->fo_TAttr.tta_YSize); num(fo->fo_TAttr.tta_Style); num(fo->fo_TAttr.tta_Flags);
    probe_s(fo->fo_TAttr.tta_Tags ? "tags " : "no tags ");
    num(fo->fo_LeftEdge); num(fo->fo_TopEdge); num(fo->fo_Width); num(fo->fo_Height);
    probe_ch('\n');
    FreeAslRequest(fr);
    ntags = 0;
    tags[0].ti_Tag = TAG_DONE;
}

/* a click on line n of a list */
static void row(UWORD id, int n, int times)
{
    struct Gadget *g = gadget(id, GTYP_BOOLGADGET);

    click(w->LeftEdge + g->LeftEdge + 12, w->TopEdge + g->TopEdge + 4 + 9 * n, 0, times);
}

static void into(UWORD id)
{
    struct Gadget *g = gadget(id, GTYP_STRGADGET);

    click(w->LeftEdge + g->LeftEdge + 2, w->TopEdge + g->TopEdge + 4, 0, 1);
}

static void clear(void) { key(0x32, IEQUALIFIER_RCOMMAND); }

static void all(void)
{
    tag(ASLFO_DoStyle, TRUE); tag(ASLFO_DoFrontPen, TRUE); tag(ASLFO_DoBackPen, TRUE); tag(ASLFO_DoDrawMode, TRUE);
}

/* a click into cell n of 4 of a palette */
static void pen(UWORD id, int n)
{
    struct Gadget *g = gadget(id, GTYP_CUSTOMGADGET);

    if (g)
        click(w->LeftEdge + g->LeftEdge + 15 + 29 * n, w->TopEdge + g->TopEdge + 12, 0, 1);
}

#if PART > 1
static struct Window *open_again(void)
{
    struct Window *before = IntuitionBase->ActiveWindow, *n;
    int i;

    answer = -1;
    CreateNewProcTags(NP_Entry, (ULONG)child, NP_StackSize, 16384, NP_Name, (ULONG)"asl probe", TAG_DONE);
    for (i = 0; i < 150; i++) {
        Delay(2);
        n = IntuitionBase->ActiveWindow;
        if (n && n != before && n->Title && n->UserPort)
            break;
    }
    Delay(25);
    return n;
}

static void done_once(void)
{
    int i;

    for (i = 0; i < 100 && answer < 0; i++)
        Delay(2);
    probe_s("answer "); num(answer);
    probe_ch('['); str((char *)fo->fo_Attr.ta_Name); probe_s("] ");
    num(fo->fo_Attr.ta_YSize); num(fo->fo_Attr.ta_Style); num(fo->fo_Attr.ta_Flags); probe_ch('\n');
}
#endif

#if PART == 3
static UBYTE table[] = { 3, 1, 0, 2 };
static STRPTR modes[] = { (STRPTR)"Drawing", (STRPTR)"One", (STRPTR)"Two", NULL };
static int calls;

static ULONG filter_hook(register struct Hook *h __asm("a0"), register struct TextAttr *ta __asm("a1"),
                         register struct FontRequester *r __asm("a2"))
{
    calls++;
    return r == fo && ta->ta_YSize <= 10 && ta->ta_Name[0] != 'C';
}
static struct Hook filter = { { NULL, NULL }, (ULONG (*)())filter_hook, NULL, NULL };

static ULONG old_filter(ULONG mask, struct TextAttr *ta, struct FontRequester *r)
{
    return mask == FOF_FILTERFUNC && r == fo && ta->ta_YSize >= 10;
}
#endif

int main(void)
{
    if (!init())
        return 20;
    fonts();

#if PART == 1
    begin("cancel at once"); hit(w, 2); result();
    begin("OK at once"); hit(w, 1); result();

    begin("the name list");
    row(3, 1, 1); state("birch");
    row(3, 3, 1); state("dogwood");
    row(3, 0, 1); state("amber");
    row(3, 4, 1); state("Elm");
    row(3, 2, 1); state("Cedar");
    row(3, 9, 1); state("below the last");
    row(3, 1, 1); state("birch");
    hit(w, 1); result();

    begin("the size list");
    row(3, 3, 1); state("dogwood");
    row(5, 4, 1); state("row 4");
    row(5, 8, 1); state("row 8");
    row(3, 0, 1); state("amber");
    row(3, 1, 1); state("birch");
    row(3, 3, 1); state("dogwood");
    hit(w, 1); result();

    begin("double click on a name"); row(3, 1, 2); state("birch"); result();
    begin("double click on a size"); row(3, 3, 1); row(5, 2, 2); state("9"); result();

    all(); tag(ASLFO_InitialHeight, 230); begin("styles");
    hit(w, 8); state("bold"); hit(w, 9); state("italic"); hit(w, 10); state("underlined");
    hit(w, 7); state("plain"); hit(w, 7); state("plain again");
    hit(w, 9); state("italic"); hit(w, 9); state("italic again"); hit(w, 10); state("underlined");
    row(3, 3, 1); state("dogwood");
    hit(w, 1); result();

    all(); tag(ASLFO_InitialHeight, 230); begin("pens and mode");
    pen(11, 2); state("text 2"); pen(12, 3); state("field 3");
    hit(w, 13); state("mode"); hit(w, 13); state("mode"); hit(w, 13); state("mode");
    hit(w, 13); hit(w, 13); state("mode twice");
    hit(w, 1); result();
    all(); tag(ASLFO_InitialHeight, 230); begin("pens, mode, cancel");
    pen(11, 2); pen(12, 3); hit(w, 13); hit(w, 8); row(3, 0, 1); state("all"); hit(w, 2); result();

    begin("typing a name"); into(4); clear(); state("clear");
    key(0x20, 0); state("a"); key(0x44, 0); state("Return");
    into(4); clear(); key(0x33, 0); key(0x12, 0); key(0x22, 0); state("ced"); key(0x44, 0); state("Return");
    into(4); clear(); key(0x31, 0); key(0x31, 0); state("zz"); key(0x44, 0); state("Return");
    into(4); clear(); key(0x44, 0); state("empty, Return");
    hit(w, 1); result();
    begin("typing a size"); row(3, 0, 1); into(6); clear(); state("clear");
    key(0x09, 0); state("9"); key(0x44, 0); state("Return");
    into(6); clear(); key(0x01, 0); key(0x03, 0); state("13"); key(0x44, 0); state("Return");
    row(3, 3, 1); state("dogwood");
    into(6); clear(); key(0x01, 0); key(0x04, 0); key(0x44, 0); state("14, Return");
    into(6); clear(); key(0x05, 0); key(0x05, 0); key(0x44, 0); state("55, Return");
    into(6); clear(); key(0x44, 0); state("empty, Return");
    hit(w, 1); result();
    begin("typing a size, then OK"); row(3, 0, 1); into(6); clear(); key(0x01, 0); key(0x04, 0); hit(w, 1); result();
    begin("typing a name, then OK"); into(4); clear(); key(0x20, 0); hit(w, 1); result();
    begin("typing a wrong name, then OK"); into(4); clear(); key(0x31, 0); hit(w, 1); result();
    begin("typing a name and Return twice"); into(4); clear(); key(0x20, 0); key(0x44, 0); key(0x44, 0); state("Return"); result();

#elif PART == 2
    tag(ASLFO_InitialName, (ULONG)"dogwood.font"); tag(ASLFO_InitialSize, 10); begin("cursor keys, name active");
    key(0x4d, 0); state("down"); key(0x4d, 0); state("down");
    key(0x4c, 0); state("up"); key(0x4d, IEQUALIFIER_LSHIFT); state("shift down"); key(0x4c, IEQUALIFIER_LSHIFT); state("shift up");
    result();
    tag(ASLFO_InitialName, (ULONG)"dogwood.font"); tag(ASLFO_InitialSize, 10); begin("cursor keys, size active");
    into(6); key(0x4d, 0); state("down"); key(0x4d, 0); state("down");
    key(0x4c, 0); state("up"); key(0x4d, IEQUALIFIER_LSHIFT); state("shift down"); key(0x4c, IEQUALIFIER_LSHIFT); state("shift up");
    result();
    tag(ASLFO_InitialName, (ULONG)"dogwood"); tag(ASLFO_InitialSize, 10); begin("cursor keys, no string gadget active");
    row(3, 3, 1); state("dogwood");
    key(0x4d, 0); state("down"); key(0x4d, 0); state("down"); key(0x4d, 0); state("down");
    key(0x4c, 0); state("up"); key(0x4d, IEQUALIFIER_LSHIFT); state("shift down"); key(0x4c, IEQUALIFIER_LSHIFT); state("shift up");
    row(3, 3, 1); row(5, 3, 1); state("10");
    key(0x4d, 0); state("down"); key(0x4c, 0); state("up"); key(0x20, 0); state("a"); key(0x44, 0); state("Return");
    result();
    tag(ASLFO_InitialName, (ULONG)"Cedar.font"); begin("shortcuts");
    row(3, 3, 1); state("dogwood");
    key(0x28, IEQUALIFIER_RCOMMAND); state("Amiga-L"); key(0x28, IEQUALIFIER_RCOMMAND); state("Amiga-L");
    key(0x36, IEQUALIFIER_RCOMMAND); state("Amiga-N");
    key(0x13, IEQUALIFIER_RCOMMAND); state("Amiga-R");
    row(3, 0, 1); row(5, 2, 1); state("amber");
    key(0x22, IEQUALIFIER_RCOMMAND); Delay(50); state("Amiga-D");
    key(0x18, IEQUALIFIER_RCOMMAND); result();
    begin("shortcuts, name active");
    key(0x36, IEQUALIFIER_RCOMMAND); state("Amiga-N"); key(0x28, IEQUALIFIER_RCOMMAND); state("Amiga-L");
    key(0x33, IEQUALIFIER_RCOMMAND); state("Amiga-C"); result();
    begin("shortcuts, size active"); into(6);
    key(0x36, IEQUALIFIER_RCOMMAND); state("Amiga-N"); key(0x28, IEQUALIFIER_RCOMMAND); state("Amiga-L"); result();
    begin("Amiga-C"); row(3, 0, 1); key(0x33, IEQUALIFIER_RCOMMAND); result();
    begin("Tab"); key(0x42, 0); state("Tab"); key(0x42, 0); state("Tab"); key(0x42, IEQUALIFIER_LSHIFT); state("shift Tab"); result();
    begin("whole names"); into(4); clear(); key(0x20, 0); key(0x37, 0); key(0x35, 0); key(0x12, 0); key(0x13, 0); state("amber");
    key(0x44, 0); state("Return"); row(3, 1, 1); state("birch"); result();
    begin("Return in both"); key(0x44, 0); state("Return"); key(0x44, 0); state("Return"); key(0x44, 0); state("Return"); result();

    tag(ASLFO_MinHeight, 9); tag(ASLFO_MaxHeight, 12); begin("9 to 12");
    row(3, 3, 1); state("dogwood"); row(3, 0, 1); state("amber");
    into(6); clear(); key(0x05, 0); key(0x05, 0); key(0x44, 0); state("55, Return"); result();
    tag(ASLFO_MinHeight, 25); tag(ASLFO_MaxHeight, 40); begin("25 to 40"); row(3, 0, 1); state("line 0"); result();
    tag(ASLFO_MinHeight, 70); tag(ASLFO_MaxHeight, 80); begin("70 to 80"); hit(w, 1); result();
    tag(ASLFO_FixedWidthOnly, TRUE); begin("fixed width"); row(3, 1, 1); state("line 1"); result();
    tag(ASLFO_MaxHeight, 40); tag(ASLFO_InitialName, (ULONG)"Elm_tree_with_long_name.font"); tag(ASLFO_InitialSize, 30);
    begin("Elm 30"); hit(w, 1); result();
    tag(ASLFO_InitialSize, 9); tag(ASLFO_InitialStyle, FSF_BOLD); tag(ASLFO_InitialFlags, 0x24); tag(ASLFO_InitialFrontPen, 2);
    tag(ASLFO_InitialBackPen, 3); tag(ASLFO_InitialDrawMode, 1); tag(ASLFO_UserData, 77);
    begin("initial values, no gadgets"); probe_s("user data "); num((LONG)fo->fo_UserData); probe_ch('\n'); hit(w, 1); result();

    P_SECTION("the same requester again");
    fr = AllocAslRequest(ASL_FontRequest, tags);
    w = open_again(); state("open"); row(3, 1, 1); state("birch"); hit(w, 1); done_once();
    w = open_again(); state("open"); row(3, 0, 1); state("amber"); hit(w, 2); done_once();
    w = open_again(); state("open"); result();
#else
    tag(ASLFO_InitialFlags, 0x24); begin("initial flags"); hit(w, 1); result();
    tag(ASLFO_InitialFlags, 0x24); begin("initial flags, another name"); row(3, 3, 1); hit(w, 1); result();
    tag(ASLFO_InitialStyle, FSF_BOLD); begin("initial style"); hit(w, 1); result();
    tag(ASLFO_InitialStyle, FSF_BOLD); begin("initial style, another name"); row(3, 3, 1); hit(w, 1); result();
    tag(ASLFO_InitialStyle, 0); begin("initial style 0"); hit(w, 1); result();
    tag(ASLFO_InitialSize, 20); begin("initial size 20"); hit(w, 1); result();
    tag(ASLFO_InitialSize, 9); begin("initial size 9"); hit(w, 1); result();
    tag(ASLFO_InitialName, (ULONG)"DOGWOOD.FONT"); begin("capitals"); hit(w, 1); result();
    tag(ASLFO_InitialName, (ULONG)"dog"); begin("part of a name"); hit(w, 1); result();
    tag(ASLFO_InitialName, (ULONG)"zz.font"); begin("after the last name"); hit(w, 1); result();
    tag(ASLFO_InitialName, (ULONG)""); begin("no name"); hit(w, 1); result();
    tag(ASLFO_InitialName, (ULONG)"nosuch.font"); tag(ASLFO_InitialSize, 13); begin("unknown font"); row(3, 0, 1); state("amber"); hit(w, 1); result();
    tag(ASLFO_InitialName, (ULONG)"nosuch.font"); tag(ASLFO_InitialSize, 13); begin("unknown font, OK"); hit(w, 1); result();

    all(); tag(ASLFO_InitialHeight, 230); tag(ASLFO_InitialName, (ULONG)"amber.font"); tag(ASLFO_InitialSize, 11);
    tag(ASLFO_InitialFrontPen, 2); tag(ASLFO_InitialBackPen, 3); tag(ASLFO_InitialStyle, 1); begin("Restore");
    row(3, 1, 1); pen(11, 0); pen(12, 1); hit(w, 13); hit(w, 7); state("changed");
    key(0x13, IEQUALIFIER_RCOMMAND); state("Amiga-R"); hit(w, 1); result();

    begin("Rescan"); row(3, 0, 1); family("beech", 8, (const UBYTE *)"\10\12"); state("beech made");
    key(0x22, IEQUALIFIER_RCOMMAND); Delay(50); state("Amiga-D"); result();

    all(); begin("another size"); row(3, 3, 1); row(5, 3, 1); hit(w, 8);
    SizeWindow(w, 60, 30); Delay(25); num(w->Width); num(w->Height); state("60, 30"); hit(w, 1); result();

    tag(ASLFO_FilterFunc, (ULONG)&filter); begin("FilterFunc"); probe_s(calls ? "called\n" : "not called\n");
    row(3, 1, 1); state("line 1"); result();
    tag(ASLFO_HookFunc, (ULONG)old_filter); tag(ASLFO_Flags, FOF_FILTERFUNC); begin("HookFunc"); result();
    tag(ASLFO_HookFunc, (ULONG)old_filter); begin("HookFunc without a flag"); result();
    tag(ASLFO_Flags, FOF_DOSTYLE | FOF_FIXEDWIDTHONLY); begin("ASLFO_Flags"); result();
    tag(ASLFO_SampleText, (ULONG)"Hello"); begin("ASLFO_SampleText"); result();

    all(); tag(ASLFO_InitialHeight, 230); tag(ASLFO_FrontPens, (ULONG)table); tag(ASLFO_BackPens, (ULONG)table);
    begin("pen tables"); pen(11, 3); pen(12, 0); state("4th, 1st"); hit(w, 1); result();
    all(); tag(ASLFO_InitialHeight, 230); tag(ASLFO_FrontPens, (ULONG)table); tag(ASLFO_MaxFrontPen, 2);
    begin("pen table, 2"); pen(11, 0); state("1st"); hit(w, 1); result();
    all(); tag(ASLFO_InitialHeight, 230); tag(ASLFO_ModeList, (ULONG)modes); tag(ASLFO_InitialDrawMode, 1);
    begin("mode list"); hit(w, 13); hit(w, 1); result();
    all(); tag(ASLFO_InitialHeight, 230); tag(ASLFO_InitialFrontPen, 7); tag(ASLFO_InitialDrawMode, 9);
    begin("out of range"); hit(w, 1); result();
    begin("close gadget"); click(w->LeftEdge + 8, w->TopEdge + 4, 0, 1); result();
#endif

    fonts_done();
    probe_flush();
    return 0;
}
