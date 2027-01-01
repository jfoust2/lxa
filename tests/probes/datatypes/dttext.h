/*
 * Helpers for the probes of text.datatype and ascii.datatype.
 */
static void wr(const char *name, const char *data, LONG len)
{
    BPTR f = Open((STRPTR)name, MODE_NEWFILE);
    if (len < 0) for (len = 0; data[len]; len++) ;
    if (f) { Write(f, (APTR)data, len); Close(f); }
}

static void quoted(const UBYTE *s, LONG n)
{
    LONG i;
    probe_ch('"');
    for (i = 0; i < n; i++)
        if (s[i] < 32 || s[i] > 126) { probe_ch('\\'); probe_hex(s[i], 2); } else probe_ch(s[i]);
    probe_ch('"');
}

/* every segment of text the object has */
static void lines(Object *o, int max)
{
    struct List *l = NULL;
    struct Line *n;
    int c = 0;
    ULONG r = get1(o, TDTA_LineList, (ULONG *)&l);
    probe_s("  lines: "); probe_dec(r); if (!l) { probe_s(" NULL\n"); return; }
    for (n = (struct Line *)l->lh_Head; n->ln_Link.mln_Succ; n = (struct Line *)n->ln_Link.mln_Succ) c++;
    probe_ch(' '); probe_dec(c); probe_ch('\n');
    for (n = (struct Line *)l->lh_Head; n->ln_Link.mln_Succ && max-- > 0; n = (struct Line *)n->ln_Link.mln_Succ)
    {
        probe_s("    at "); probe_dec(n->ln_XOffset); probe_ch(','); probe_dec(n->ln_YOffset);
        probe_s(" size "); probe_dec(n->ln_Width); probe_ch('x'); probe_dec(n->ln_Height);
        probe_s(" flags "); probe_dec(n->ln_Flags); probe_s(" pens "); probe_dec(n->ln_FgPen); probe_ch(','); probe_dec(n->ln_BgPen);
        probe_s(" style "); probe_dec(n->ln_Style); probe_s(n->ln_Data ? " data " : " ");
        probe_dec(n->ln_TextLen); probe_ch(' ');
        if (n->ln_Text) quoted(n->ln_Text, n->ln_TextLen > 60 ? 60 : n->ln_TextLen); else probe_s("NULL");
        probe_ch('\n');
    }
}

static void attrs(Object *o)
{
    static const struct { ULONG tag; const char *name; int kind; } at[] =
    {
        { DTA_TopVert, "TopVert", 0 }, { DTA_VisibleVert, "VisVert", 0 }, { DTA_TotalVert, "TotVert", 0 }, { DTA_VertUnit, "VertUnit", 0 },
        { DTA_TopHoriz, "TopHoriz", 0 }, { DTA_VisibleHoriz, "VisHoriz", 0 }, { DTA_TotalHoriz, "TotHoriz", 0 }, { DTA_HorizUnit, "HorizUnit", 0 },
        { DTA_NominalVert, "NominalVert", 0 }, { DTA_NominalHoriz, "NominalHoriz", 0 }, { DTA_ObjName, "ObjName", 2 },
        { DTA_TextAttr, "TextAttr", 1 }, { DTA_TextFont, "TextFont", 1 }, { DTA_Data, "Data", 1 }, { DTA_TriggerMethods, "Triggers", 1 }, { DTA_Methods, "Methods", 1 },
        { TDTA_Buffer, "Buffer", 1 }, { TDTA_BufferLen, "BufferLen", 0 }, { TDTA_LineList, "LineList", 1 }, { TDTA_WordSelect, "WordSelect", 2 },
        { TDTA_WordDelim, "WordDelim", 2 }, { TDTA_WordWrap, "WordWrap", 0 }, { 0, NULL, 0 }
    };
    int i;
    probe_s(" ");
    for (i = 0; at[i].name; i++)
    {
        ULONG v = 0x55, r = get1(o, at[i].tag, &v);
        probe_ch(' '); probe_s(at[i].name); probe_ch('='); probe_dec(r); probe_ch(':');
        if (at[i].kind == 0) probe_dec(v);
        else if (at[i].kind == 1) probe_s(v ? "set" : "NULL");
        else if (v) { int n = 0; while (((UBYTE *)v)[n]) n++; quoted((UBYTE *)v, n); }
        else probe_s("NULL");
    }
    probe_ch('\n');
}
