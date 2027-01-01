/*
 * Probe (Phase 253): text objects - attributes, the text buffer and the
 * lines text.datatype makes of plain text, tabs, line ends, escape
 * sequences, long lines and FTXT files; word wrap; fonts. (3.1 crashes on an
 * FTXT file without a CHRS chunk.)
 */
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"

static int nr;
static void one(const char *what, const char *data, LONG len, ULONG t1, ULONG d1)
{
    struct TagItem t[7];
    Object *o;
    ULONG b = 0, n = 0, r;
    char name[] = "RAM:ta";

    name[5] = 'a' + nr++ % 26;
    P_SECTION(what);
    wr(name, data, len);
    t[0].ti_Tag = GA_Left; t[0].ti_Data = 16; t[1].ti_Tag = GA_Top; t[1].ti_Data = 30; t[2].ti_Tag = GA_Width; t[2].ti_Data = 160;
    t[3].ti_Tag = GA_Height; t[3].ti_Data = 40; t[4].ti_Tag = t1; t[4].ti_Data = d1; t[5].ti_Tag = TAG_DONE;
    SetIoErr(0);
    o = NewDTObjectA((APTR)name, t);
    if (!o) { P_LONG("no object", IoErr()); return; }
    attrs(o);
    get1(o, TDTA_Buffer, &b); get1(o, TDTA_BufferLen, &n);
    if (b) { probe_s("  buffer "); quoted((UBYTE *)b, n > 80 ? 80 : n); probe_ch('\n'); }
    lines(o, 3);
    {
        ULONG m[3];
        m[0] = DTM_PROCLAYOUT; m[1] = 0; m[2] = 1;
        r = DoDTMethodA(o, w, NULL, (Msg)m);
        P_LONG("layout", r);
    }
    attrs(o);
    lines(o, 30);
    DisposeDTObject(o);
    DeleteFile((STRPTR)name);
}

int main(void)
{
    static UWORD pens[] = { ~0 };
    static struct TagItem st[] = { { SA_Width, 640 }, { SA_Height, 200 }, { SA_Depth, 3 }, { SA_DisplayID, 0x8000 }, { SA_Pens, (ULONG)pens }, { TAG_DONE } };
    static struct TagItem wt[] = { { WA_CustomScreen, 0 }, { WA_Top, 20 }, { WA_Width, 300 }, { WA_Height, 120 }, { WA_IDCMP, IDCMP_IDCMPUPDATE }, { WA_Flags, WFLG_ACTIVATE }, { TAG_DONE } };
    struct Screen *s;
    Object *o;
    int i;
    static char big[3000];

    if (!dt_open()) return 0;
    if (!(s = OpenScreenTagList(NULL, st))) return 0;
    wt[0].ti_Data = (ULONG)s;
    if (!(w = OpenWindowTagList(NULL, wt))) return 0;

    one("plain", "Hello there.\nThis is the second line.\n\nFourth\n", -1, TAG_IGNORE, 0);
    one("no line feed at the end", "One\nTwo", -1, TAG_IGNORE, 0);
    one("tabs", "a\tb\tc\n12345678\tx\n\tindent\n1234567\ty\n", -1, TAG_IGNORE, 0);
    one("carriage returns", "one\r\ntwo\rthree\n", -1, TAG_IGNORE, 0);
    one("bell, backspace, form feed", "a\007b\bc\nx\fy\n", -1, TAG_IGNORE, 0);
    one("styles", "a\033[1mbold\033[0m plain \033[3mit\033[4mit+ul\033[0m.\n\033[7minverse\033[27m no\033[22m\n", -1, TAG_IGNORE, 0);
    one("colours", "\033[31mred\033[32;43mboth\033[39;49mnone\033[0;33;1mx\033[mend\n", -1, TAG_IGNORE, 0);
    one("CSI byte", "a\2331mbold\2330mplain\n", -1, TAG_IGNORE, 0);
    one("other sequences", "a\033[2Jb\033[5;7Hc\033cd\033[>1le\033Pf\n", -1, TAG_IGNORE, 0);
    one("more sequences", "a\033[1;4;3mb\033[22mc\033[23md\033[24me\033[1mf\033[21mg\033[37;47mh\033[38mi\033[48mj\033[30;40mk\033[90ml\033[;1mm\033[ 1mn\033[1 mo\n", -1, TAG_IGNORE, 0);
    one("sequence cut off", "a\033[1", -1, TAG_IGNORE, 0);
    one("escape at the end", "a\033", -1, TAG_IGNORE, 0);
    one("vertical tab", "a\vb\fc\n\r\nd\021e\023\177\n", -1, TAG_IGNORE, 0);
    one("reverse and colours", "\033[32m\033[7ma\033[33mb\033[7mc\033[43md\033[0me\n", -1, TAG_IGNORE, 0);
    one("latin letters", "Gr\374\337e\240x\255y\n", -1, TAG_IGNORE, 0);
    one("long line", "The quick brown fox jumps over the lazy dog and runs away from it as fast as it can.\nshort\n", -1, TAG_IGNORE, 0);
    one("long line, word wrap", "The quick brown fox jumps over the lazy dog and runs away from it as fast as it can.\nshort\n", -1, TDTA_WordWrap, TRUE);
    one("word wrap, two spaces at the end", "1234567890123456789  ab\n12345678901234567890 cd\n", -1, TDTA_WordWrap, TRUE);
    one("word wrap and styles", "some \033[1mbold words that\033[0m go over the end of the line\n", -1, TDTA_WordWrap, TRUE);
    one("FTXT", "FORM\0\0\0\44FTXTCHRS\0\0\0\6Hello\nCHRS\0\0\0\6World\n", 44, TAG_IGNORE, 0);
    one("one line feed", "\n", 1, TAG_IGNORE, 0);
    {
        static struct TextAttr ta = { (STRPTR)"topaz.font", 9, 0, 0 };
        one("topaz 9, italic", "a\033[3mbc\033[4md\033[1me\033[0mf\n\033[3mx\ny\033[1mz\n", -1, DTA_TextAttr, (ULONG)&ta);
        one("topaz 9", "Hello\n\tx\n", -1, DTA_TextAttr, (ULONG)&ta);
    }
    {
        /* fonts that differ only in their measures */
        static const WORD ms[][4] = { { 8, 4, 8, 0 }, { 12, 9, 8, 0 }, { 12, 9, 12, 0 }, { 15, 11, 10, 0 }, { 20, 15, 11, 0 }, { 30, 20, 9, 0 }, { 8, 6, 7, 0 }, { 10, 8, 6, 0 }, { 8, 6, 5, 0 }, { 30, 20, 14, 0 }, { 8, 6, 8, FPF_PROPORTIONAL }, { 12, 9, 10, FPF_PROPORTIONAL } };
        static struct TextFont ft[12];
        static struct TextAttr fa = { (STRPTR)"made_up.font", 0, 0, 0 };
        static struct TextAttr t8 = { (STRPTR)"topaz.font", 8, 0, 0 };
        struct TextFont *tp = OpenFont(&t8);
        for (i = 0; i < 12; i++)
        {
            ft[i] = *tp;
            ft[i].tf_Message.mn_Node.ln_Name = (char *)"made_up.font"; ft[i].tf_Message.mn_ReplyPort = NULL; ft[i].tf_Accessors = 0;
            ft[i].tf_YSize = ms[i][0]; ft[i].tf_Baseline = ms[i][1]; ft[i].tf_XSize = ms[i][2];
            ft[i].tf_Flags &= ~FPF_REMOVED; ft[i].tf_Flags |= ms[i][3];
            AddFont(&ft[i]);
            fa.ta_YSize = ms[i][0];
            probe_dec(ms[i][0]); probe_ch(' '); probe_dec(ms[i][1]); probe_ch(' '); probe_dec(ms[i][2]); probe_s(ms[i][3] ? " proportional\n" : "\n");
            one("made-up font", "a\033[3mbcd\033[0mab\tc\n", -1, DTA_TextAttr, (ULONG)&fa);
            RemFont(&ft[i]);
        }
        CloseFont(tp);
    }
    for (i = 0; i < 2999; i++) big[i] = i % 50 == 49 ? '\n' : 'a' + i % 26;
    one("60 lines", big, 2999, TAG_IGNORE, 0);

    P_SECTION("in memory");
    {
        static const ULONG cl[][2] = { { GID_TEXT, 0 } };
        struct TagItem t[6];
        static char txt[] = "Memory text\nline 2\n";
        ULONG b = 0, m[3];
        char *mem = AllocVec(sizeof txt, MEMF_PUBLIC);      /* the object frees it */
        for (i = 0; i < (int)sizeof txt; i++) mem[i] = txt[i];
        t[0].ti_Tag = DTA_SourceType; t[0].ti_Data = DTST_RAM; t[1].ti_Tag = DTA_GroupID; t[1].ti_Data = cl[0][0];
        t[2].ti_Tag = TDTA_Buffer; t[2].ti_Data = (ULONG)mem; t[3].ti_Tag = TDTA_BufferLen; t[3].ti_Data = sizeof(txt) - 1; t[4].ti_Tag = TAG_DONE;
        o = NewDTObjectA(NULL, t);
        P_NULL("object", o);
        if (o)
        {
            attrs(o);
            get1(o, TDTA_Buffer, &b); P_BOOL("the program's buffer", b == (ULONG)mem);
            m[0] = DTM_PROCLAYOUT; m[1] = 0; m[2] = 1;
            P_LONG("layout", DoDTMethodA(o, w, NULL, (Msg)m));
            lines(o, 5);
            DisposeDTObject(o);
        }
    }
    P_SECTION("methods");
    wr("RAM:m", "text\n", -1);
    if ((o = NewDTObjectA((APTR)"RAM:m", NULL)))
    {
        ULONG *m = NULL;
        struct DTMethod *tr;
        struct FrameInfo fi; struct dtFrameBox fb; UBYTE *z = (UBYTE *)&fi;
        for (m = GetDTMethods(o); m && *m != ~0UL; m++) { probe_ch(' '); probe_hex(*m, 3); }
        probe_ch('\n');
        for (tr = GetDTTriggerMethods(o); tr && tr->dtm_Label; tr++)
        { probe_s("  trigger "); probe_s((char *)tr->dtm_Label); probe_ch(' '); probe_s((char *)tr->dtm_Command); probe_ch(' '); probe_dec(tr->dtm_Method); probe_ch('\n'); }
        for (i = 0; i < (int)sizeof fi; i++) z[i] = 0;
        fb.MethodID = DTM_FRAMEBOX; fb.dtf_GInfo = NULL; fb.dtf_ContentsInfo = NULL; fb.dtf_FrameInfo = &fi; fb.dtf_SizeFrameInfo = sizeof fi; fb.dtf_FrameFlags = 0;
        dom(o, &fb);
        probe_s("  framebox "); probe_dec(fi.fri_Dimensions.Width); probe_ch(' '); probe_dec(fi.fri_Dimensions.Height); probe_ch(' '); probe_dec(fi.fri_Dimensions.Depth);
        probe_ch(' '); probe_hex(fi.fri_Flags, 8); probe_ch('\n');
        DisposeDTObject(o);
    }
    CloseWindow(w);
    CloseScreen(s);
    dt_close();
    return 0;
}
