/*
 * Probe (Phase 253): where text.datatype breaks lines with TDTA_WordWrap.
 */
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"

static void one(const char *data, int width)
{
    struct TagItem t[6];
    Object *o;
    ULONG m[3], v = 0;
    struct List *l = NULL;
    struct Line *n;

    wr("RAM:w", data, -1);
    t[0].ti_Tag = GA_Left; t[0].ti_Data = 16; t[1].ti_Tag = GA_Top; t[1].ti_Data = 30; t[2].ti_Tag = GA_Width; t[2].ti_Data = width;
    t[3].ti_Tag = GA_Height; t[3].ti_Data = 40; t[4].ti_Tag = TDTA_WordWrap; t[4].ti_Data = TRUE; t[5].ti_Tag = TAG_DONE;
    o = NewDTObjectA((APTR)"RAM:w", t);
    probe_dec(width); probe_ch(' '); { int k = 0; while (data[k]) k++; quoted((UBYTE *)data, k); }
    if (!o) { probe_s(" none\n"); return; }
    m[0] = DTM_PROCLAYOUT; m[1] = 0; m[2] = 1;
    DoDTMethodA(o, w, NULL, (Msg)m);
    get1(o, DTA_TotalVert, &v); probe_s(" -> "); probe_dec(v);
    get1(o, DTA_TotalHoriz, &v); probe_ch('x'); probe_dec(v);
    get1(o, TDTA_LineList, (ULONG *)&l);
    if (l) for (n = (struct Line *)l->lh_Head; n->ln_Link.mln_Succ; n = (struct Line *)n->ln_Link.mln_Succ)
    { probe_ch(' '); probe_dec(n->ln_XOffset); probe_ch(':'); quoted(n->ln_Text, n->ln_TextLen); if (n->ln_Width != 8 * n->ln_TextLen) probe_dec(n->ln_Width); probe_ch(n->ln_Flags & 1 ? '/' : '+'); }
    probe_ch('\n');
    DisposeDTObject(o);
}

int main(void)
{
    static UWORD pens[] = { ~0 };
    static struct TagItem st[] = { { SA_Width, 640 }, { SA_Height, 200 }, { SA_Depth, 2 }, { SA_DisplayID, 0x8000 }, { SA_Pens, (ULONG)pens }, { TAG_DONE } };
    static struct TagItem wt[] = { { WA_CustomScreen, 0 }, { WA_Top, 20 }, { WA_Width, 300 }, { WA_Height, 120 }, { WA_IDCMP, IDCMP_IDCMPUPDATE }, { WA_Flags, WFLG_ACTIVATE }, { TAG_DONE } };
    struct Screen *s;
    if (!dt_open()) return 0;
    if (!(s = OpenScreenTagList(NULL, st))) return 0;
    wt[0].ti_Data = (ULONG)s;
    if (!(w = OpenWindowTagList(NULL, wt))) return 0;

    /* Where a word is longer than a line, and after most tabs, 3.1 loses a
     * letter; lxa keeps the text, so those cases are not here. */
    P_SECTION("words");
    one("1234567\n", 80); one("12345678\n", 80); one("123456789\n", 80); one("1234567890\n", 80);
    one("1234567890 a\n", 80); one("123456789 a\n", 80); one("12345678 a\n", 80); one("1234 678 012\n", 80);
    one("a b c d e f g h i j\n", 80); one("a  b  c  d  e  f\n", 80); one("          x\n", 80); one("           x\n", 80); one("aa           bb\n", 80);
    one("1234567890", 80); one("12345 78901", 80);
    P_SECTION("other widths");
    one("1234567890 a\n", 81); one("1234567890 a\n", 87); one("1234567890 a\n", 88); one("12345 789012\n", 84); one("a b\n", 8);
    P_SECTION("tabs");
    one("1234\tabcd\n", 100); one("12345\tabcd\n", 100); one("123456\tabcd\n", 100); one("1234567\tabcd\n", 100); one("\tabcd\n", 300); one("a\tb\tc\td\n", 300);
    one("12345678\tabc\n", 80); one("abcdefghij\tab\n", 80); one("a bbbbbbbb\tcc dd\n", 80);
    P_SECTION("after a break");
    one("aa bbbbbbb cccc dddd\n", 80); one("aaaa bb cccccccc dddd\n", 80); one("aa bbbbbbb\ncc\n", 80); one("a bbbbbbbbb\n", 80); one("a bbbbbbbbbb\n", 80);
    P_SECTION("styles");
    one("abc def\033[1m ghijkl\033[0m mn\n", 80);
    one("\033[3mabcdef ghijkl mn\n", 80); one("\033[3mabcdefghi\n", 80); one("ab \033[3mcd ef gh ij\n", 80); one("\033[3m123456789\033[0m x\n", 80);
    one("ab\r\ncd ef gh ij\r\n", 80);
    CloseWindow(w); CloseScreen(s); dt_close();
    return 0;
}
