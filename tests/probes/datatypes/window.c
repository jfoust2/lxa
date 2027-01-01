/*
 * Probe (Phase 253): a picture object in a window - AddDTObject(), the
 * IDCMP_IDCMPUPDATE messages of the layout, scrolling, RefreshDTObjectA(),
 * RemoveDTObject() and DTM_WRITE.
 */
#include "dtprobe.h"

static struct Window *w;

static const struct { ULONG tag; const char *name; } names[] =
{
    { GA_ID, "GA_ID" }, { DTA_Busy, "Busy" }, { DTA_Sync, "Sync" }, { DTA_TopVert, "TopVert" }, { DTA_VisibleVert, "VisVert" }, { DTA_TotalVert, "TotVert" },
    { DTA_TopHoriz, "TopHoriz" }, { DTA_VisibleHoriz, "VisHoriz" }, { DTA_TotalHoriz, "TotHoriz" }, { DTA_VertUnit, "VertUnit" }, { DTA_HorizUnit, "HorizUnit" },
    { DTA_Title, "Title" }, { DTA_Data, "Data" }, { DTA_ErrorLevel, "ErrorLevel" }, { DTA_ErrorNumber, "ErrorNumber" }, { DTA_ErrorString, "ErrorString" },
    { DTA_PrinterStatus, "PrinterStatus" }, { DTA_NominalHoriz, "NominalHoriz" }, { DTA_NominalVert, "NominalVert" }, { 0, NULL }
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
                if (t->ti_Tag == DTA_Data) probe_s(t->ti_Data ? "set" : "NULL"); else if (t->ti_Tag == DTA_Title) probe_s((char *)t->ti_Data); else probe_dec(t->ti_Data);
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

int main(void)
{
    static UWORD pens[] = { ~0 };
    static struct ColorSpec cols[] = { {0,10,10,10},{1,0,0,0},{2,15,15,15},{3,6,8,11},{-1,0,0,0} };
    static struct TagItem st[] = { { SA_Width, 320 }, { SA_Height, 200 }, { SA_Depth, 5 }, { SA_SharePens, 1 }, { SA_Pens, (ULONG)pens }, { SA_Colors, (ULONG)cols }, { TAG_DONE } };
    struct Screen *s;
    Object *o;
    struct TagItem t[16];
    int i = 0;

    if (!dt_open()) return 0;
    s = OpenScreenTagList(NULL, st);
    if (!s) return 0;
    t[0].ti_Tag = WA_CustomScreen; t[0].ti_Data = (ULONG)s; t[1].ti_Tag = WA_Left; t[1].ti_Data = 0; t[2].ti_Tag = WA_Top; t[2].ti_Data = 20;
    t[3].ti_Tag = WA_Width; t[3].ti_Data = 200; t[4].ti_Tag = WA_Height; t[4].ti_Data = 120; t[5].ti_Tag = WA_IDCMP; t[5].ti_Data = IDCMP_IDCMPUPDATE | IDCMP_REFRESHWINDOW;
    t[6].ti_Tag = WA_Flags; t[6].ti_Data = WFLG_DRAGBAR | WFLG_ACTIVATE; t[7].ti_Tag = TAG_DONE;
    w = OpenWindowTagList(NULL, t);
    if (!w) return 0;

    ilbm("RAM:a.iff", 120, 90, 3, 1, 0, 0, 0);
    P_SECTION("object");
    t[i].ti_Tag = GA_Left; t[i++].ti_Data = 16; t[i].ti_Tag = GA_Top; t[i++].ti_Data = 30;
    t[i].ti_Tag = GA_Width; t[i++].ti_Data = 64; t[i].ti_Tag = GA_Height; t[i++].ti_Data = 40;
    t[i].ti_Tag = GA_ID; t[i++].ti_Data = 5; t[i].ti_Tag = GA_RelVerify; t[i++].ti_Data = TRUE; t[i].ti_Tag = GA_Immediate; t[i++].ti_Data = TRUE;
    t[i].ti_Tag = ICA_TARGET; t[i++].ti_Data = ICTARGET_IDCMP; t[i].ti_Tag = TAG_DONE;
    o = NewDTObjectA((APTR)"RAM:a.iff", t);
    P_NULL("object", o);
    if (!o) return 0;
    state(o);
    P_LONG("AddDTObject", AddDTObject(w, NULL, o, -1));
    P_BOOL("in the gadget list", w->FirstGadget == (struct Gadget *)o || (w->FirstGadget && w->FirstGadget->NextGadget == (struct Gadget *)o) || (w->FirstGadget && w->FirstGadget->NextGadget && w->FirstGadget->NextGadget->NextGadget == (struct Gadget *)o));
    state(o);
    messages("after add", 60);
    state(o); pixels("before refresh");
    RefreshDTObjectA(o, w, NULL, NULL);
    messages("after refresh", 60);
    state(o); pixels("drawn");
    P_LONG("TopVert 20", set1(o, DTA_TopVert, 20, TAG_IGNORE, 0)); messages("after", 20); state(o); pixels("scrolled");
    P_LONG("TopHoriz 31", set1(o, DTA_TopHoriz, 31, TAG_IGNORE, 0)); messages("after", 20); state(o); pixels("scrolled");
    P_LONG("both past the end", set1(o, DTA_TopHoriz, 500, DTA_TopVert, 500)); messages("after", 20); state(o); pixels("scrolled");
    P_LONG("negative", set1(o, DTA_TopHoriz, -5, DTA_TopVert, -5)); messages("after", 20); state(o); pixels("scrolled");
    P_LONG("same value", set1(o, DTA_TopHoriz, 0, DTA_TopVert, 0)); messages("after", 20);
    P_LONG("bigger", set1(o, GA_Width, 90, GA_Height, 50)); messages("after", 20); state(o);
    RefreshDTObjectA(o, w, NULL, NULL); messages("after refresh", 40); state(o); pixels("bigger");

    P_SECTION("write");
    {
        struct dtWrite m;
        BPTR f = Open((STRPTR)"RAM:out.iff", MODE_NEWFILE);
        LONG n;
        m.MethodID = DTM_WRITE; m.dtw_GInfo = NULL; m.dtw_FileHandle = f; m.dtw_Mode = DTWM_IFF; m.dtw_AttrList = NULL;
        P_BOOL("DTM_WRITE", DoDTMethodA(o, w, NULL, (Msg)&m));
        Close(f);
        f = Open((STRPTR)"RAM:out.iff", MODE_OLDFILE);
        n = Read(f, fbuf, sizeof fbuf); Close(f);
        P_LONG("length", n);
        if (n > 0) { P_BYTES("file", fbuf, n > 260 ? 260 : n); P_HEX("hash", probe_hash(fbuf, n)); }
    }
    P_SECTION("remove");
    P_LONG("RemoveDTObject", RemoveDTObject(w, o));
    messages("after", 20);
    state(o);
    DisposeDTObject(o);

    P_SECTION("smaller than its box");
    SetAPen(w->RPort, 2); RectFill(w->RPort, 10, 20, 109, 79);
    ilbm("RAM:s.iff", 24, 12, 3, 1, 0, 0, F_TEXTS);
    o = NewDTObjectA((APTR)"RAM:s.iff", t);
    if (o)
    {
        int y;
        ULONG v = 0;
        get1(o, DTA_ObjName, &v); P_STR("ObjName", (char *)v);
        AddDTObject(w, NULL, o, 0); messages("after add", 60); state(o);
        RefreshDTObjectA(o, w, NULL, NULL); pixels("drawn");
        for (y = 28; y < 72; y += 6) { int x; probe_s(" "); for (x = 12; x < 84; x += 4) { probe_ch(' '); probe_dec(ReadPixel(w->RPort, x, y)); } probe_ch('\n'); }
        set1(o, DTA_TopVert, 5, DTA_TopHoriz, 5); state(o);
        {
            struct dtGeneral g; struct dtSelect sl; struct Rectangle *r = (struct Rectangle *)1;
            sl.MethodID = DTM_SELECT; sl.dts_GInfo = NULL; sl.dts_Select.MinX = 20; sl.dts_Select.MinY = 32; sl.dts_Select.MaxX = 29; sl.dts_Select.MaxY = 39;
            P_LONG("DTM_SELECT", DoDTMethodA(o, w, NULL, (Msg)&sl)); get1(o, DTA_SelectDomain, (ULONG *)&r);
            if (r && (ULONG)r != 1) { struct IBox *b = (struct IBox *)r; P_LONG("  left", b->Left); P_LONG("  top", b->Top); P_LONG("  width", b->Width); P_LONG("  height", b->Height); } else P_LONG("  domain", (LONG)r);
            pixels("selected");
            g.MethodID = DTM_CLEARSELECTED; g.dtg_GInfo = NULL;
            P_LONG("DTM_CLEARSELECTED", DoDTMethodA(o, w, NULL, (Msg)&g)); r = (struct Rectangle *)1; get1(o, DTA_SelectDomain, (ULONG *)&r); P_NULL("  domain", r);
            pixels("cleared");
            g.MethodID = DTM_COPY; P_LONG("DTM_COPY", DoDTMethodA(o, w, NULL, (Msg)&g));
        }
        RemoveDTObject(w, o);
        DisposeDTObject(o);
    }
    CloseWindow(w);
    CloseScreen(s);
    dt_close();
    return 0;
}
