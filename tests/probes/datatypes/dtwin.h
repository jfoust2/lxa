/*
 * Helpers for the datatypes probes that show an object in a window.
 */
#include <datatypes/textclass.h>

static struct Window *w;

static const struct { ULONG tag; const char *name; } names[] =
{
    { GA_ID, "GA_ID" }, { DTA_Busy, "Busy" }, { DTA_Sync, "Sync" }, { DTA_TopVert, "TopVert" }, { DTA_VisibleVert, "VisVert" }, { DTA_TotalVert, "TotVert" },
    { DTA_TopHoriz, "TopHoriz" }, { DTA_VisibleHoriz, "VisHoriz" }, { DTA_TotalHoriz, "TotHoriz" }, { DTA_VertUnit, "VertUnit" }, { DTA_HorizUnit, "HorizUnit" },
    { DTA_Title, "Title" }, { DTA_Data, "Data" }, { DTA_ErrorLevel, "ErrorLevel" }, { DTA_ErrorNumber, "ErrorNumber" }, { DTA_ErrorString, "ErrorString" },
    { DTA_PrinterStatus, "PrinterStatus" }, { DTA_NominalHoriz, "NominalHoriz" }, { DTA_NominalVert, "NominalVert" },
    { TDTA_WordSelect, "WordSelect" }, { TDTA_Buffer, "Buffer" }, { TDTA_BufferLen, "BufferLen" }, { TDTA_WordWrap, "WordWrap" }, { 0, NULL }
};

static void messages(const char *when, int ticks)
{
    struct IntuiMessage *m;
    probe_s(when); probe_s(":\n");
    Delay(ticks);
    while ((m = (struct IntuiMessage *)GetMsg(w->UserPort)))
    {
        if (m->Class == IDCMP_IDCMPUPDATE)
        {
            struct TagItem *t = (struct TagItem *)m->IAddress;
            probe_s("  update code "); probe_dec(m->Code);
            for (; t && t->ti_Tag != TAG_DONE; )
            {
                int i;
                if (t->ti_Tag == TAG_MORE) { t = (struct TagItem *)t->ti_Data; continue; }
                if (t->ti_Tag == TAG_IGNORE) { t++; continue; }
                for (i = 0; names[i].name && names[i].tag != t->ti_Tag; i++) ;
                probe_ch(' ');
                if (names[i].name) probe_s(names[i].name); else probe_hex(t->ti_Tag, 8);
                probe_ch('=');
                if (t->ti_Tag == DTA_Data) probe_s(t->ti_Data ? "set" : "NULL"); else if (t->ti_Tag == DTA_ErrorString) probe_s(t->ti_Data ? (char *)t->ti_Data : "NULL"); else if (t->ti_Tag == DTA_Title) probe_s((char *)t->ti_Data); else if (t->ti_Tag == TDTA_WordSelect && t->ti_Data) { probe_ch('"'); probe_s((char *)t->ti_Data); probe_ch('"'); } else probe_dec(t->ti_Data);
                t++;
            }
            probe_ch('\n');
        }
        else { probe_s("  class "); probe_hex(m->Class, 8); probe_ch('\n'); }
        ReplyMsg((struct Message *)m);
    }
}

static void pixels(const char *what)
{
    int x, y;
    ULONG h = 2166136261UL;
    probe_s(what); probe_s(" row 31:");
    for (x = 16; x < 96; x += 4) { probe_ch(' '); probe_dec(ReadPixel(w->RPort, x, 31)); }
    for (y = 20; y < 80; y++) for (x = 10; x < 110; x++) { h ^= ReadPixel(w->RPort, x, y); h *= 16777619UL; }
    probe_s(" hash "); probe_hex(h, 8); probe_ch('\n');
}

static ULONG set1(Object *o, ULONG tag, ULONG v, ULONG tag2, ULONG v2)
{
    struct TagItem t[3];
    t[0].ti_Tag = tag; t[0].ti_Data = v; t[1].ti_Tag = tag2; t[1].ti_Data = v2; t[2].ti_Tag = TAG_DONE;
    return SetDTAttrsA(o, w, NULL, t);
}

static void state(Object *o)
{
    static const ULONG tg[] = { DTA_TopVert, DTA_VisibleVert, DTA_TotalVert, DTA_TopHoriz, DTA_VisibleHoriz, DTA_TotalHoriz };
    struct Gadget *g = (struct Gadget *)o;
    struct IBox *b = NULL;
    int i;
    probe_s("  scroll");
    for (i = 0; i < 6; i++) { ULONG v = 0; get1(o, tg[i], &v); probe_ch(' '); probe_dec(v); }
    probe_s(" gadget"); probe_ch(' '); probe_dec(g->LeftEdge); probe_ch(' '); probe_dec(g->TopEdge); probe_ch(' '); probe_dec(g->Width); probe_ch(' '); probe_dec(g->Height);
    probe_ch(' '); probe_hex(g->Flags, 4);
    get1(o, DTA_Domain, (ULONG *)&b);
    if (b) { probe_s(" domain "); probe_dec(b->Left); probe_ch(' '); probe_dec(b->Top); probe_ch(' '); probe_dec(b->Width); probe_ch(' '); probe_dec(b->Height); }
    probe_ch('\n');
}

