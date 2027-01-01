/*
 * Probe (Phase 253): a text object in a window - messages, scrolling,
 * drawing, selecting, copying, saving, the mouse.
 */
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"

static void picture(const char *what)
{
    int x, y;
    probe_s(what); probe_ch('\n');
    for (y = 28; y < 60; y++)
    {
        probe_s("  ");
        for (x = 12; x < 124; x++) { int p = ReadPixel(w->RPort, x, y); probe_ch(p ? '0' + p : '.'); }
        probe_ch('\n');
    }
}

static void hash(const char *what)
{
    int x, y;
    ULONG h = 2166136261UL;
    for (y = 20; y < 110; y++) for (x = 4; x < 240; x++) { h ^= ReadPixel(w->RPort, x, y); h *= 16777619UL; }
    probe_s(what); probe_s(" hash "); probe_hex(h, 8); probe_ch('\n');
}

static void saved(Object *o, ULONG mode, const char *what)
{
    struct dtWrite m;
    BPTR f = Open((STRPTR)"RAM:out", MODE_NEWFILE);
    LONG n;
    m.MethodID = DTM_WRITE; m.dtw_GInfo = NULL; m.dtw_FileHandle = f; m.dtw_Mode = mode; m.dtw_AttrList = NULL;
    probe_s(what); probe_ch(' '); probe_dec(DoDTMethodA(o, w, NULL, (Msg)&m));
    Close(f);
    f = Open((STRPTR)"RAM:out", MODE_OLDFILE);
    n = Read(f, fbuf, sizeof fbuf); Close(f);
    probe_s(" length "); probe_dec(n); probe_ch(' '); quoted((UBYTE *)fbuf, n > 120 ? 120 : n); probe_ch('\n');
}

static void clip(const char *what)
{
    struct IFFHandle *iff = AllocIFF();
    probe_s(what); probe_s(": clipboard");
    if (iff && (iff->iff_Stream = (ULONG)OpenClipboard(0)))
    {
        InitIFFasClip(iff);
        if (!OpenIFF(iff, IFFF_READ))
        {
            while (ParseIFF(iff, IFFPARSE_RAWSTEP) == 0)
            {
                struct ContextNode *c = CurrentChunk(iff);
                if (c && c->cn_ID != MAKE_ID('F','O','R','M') && c->cn_Scan == 0)
                { LONG n = ReadChunkBytes(iff, fbuf, 200); probe_ch(' '); probe_hex(c->cn_Type, 8); probe_ch(' '); probe_hex(c->cn_ID, 8); probe_ch(' '); quoted((UBYTE *)fbuf, n); }
            }
            CloseIFF(iff);
        }
        CloseClipboard((struct ClipboardHandle *)iff->iff_Stream);
    }
    if (iff) FreeIFF(iff);
    probe_ch('\n');
}

static void selected(Object *o)
{
    struct Rectangle *r = NULL;
    ULONG ws = 0, n = get1(o, DTA_SelectDomain, (ULONG *)&r);
    probe_s("  SelectDomain "); probe_dec(n);
    if (r) { probe_ch(' '); probe_dec(r->MinX); probe_ch(','); probe_dec(r->MinY); probe_ch('-'); probe_dec(r->MaxX); probe_ch(','); probe_dec(r->MaxY); } else probe_s(" NULL");
    get1(o, TDTA_WordSelect, &ws); probe_s(" WordSelect "); if (ws) { int k = 0; while (((UBYTE *)ws)[k]) k++; quoted((UBYTE *)ws, k); } else probe_s("NULL");
    probe_ch('\n');
}

static ULONG select(Object *o, int x0, int y0, int x1, int y1)
{
    struct dtSelect m;
    m.MethodID = DTM_SELECT; m.dts_GInfo = NULL; m.dts_Select.MinX = x0; m.dts_Select.MinY = y0; m.dts_Select.MaxX = x1; m.dts_Select.MaxY = y1;
    return DoDTMethodA(o, w, NULL, (Msg)&m);
}

static ULONG general(Object *o, ULONG id)
{
    struct dtGeneral g;
    g.MethodID = id; g.dtg_GInfo = NULL;
    return DoDTMethodA(o, w, NULL, (Msg)&g);
}

int main(void)
{
    static UWORD pens[] = { ~0 };
    static struct TagItem st[] = { { SA_Width, 640 }, { SA_Height, 200 }, { SA_Depth, 2 }, { SA_DisplayID, 0x8000 }, { SA_Pens, (ULONG)pens }, { TAG_DONE } };
    static struct TagItem wt[] = { { WA_CustomScreen, 0 }, { WA_Top, 20 }, { WA_Width, 260 }, { WA_Height, 120 }, { WA_IDCMP, IDCMP_IDCMPUPDATE | IDCMP_REFRESHWINDOW }, { WA_Flags, WFLG_ACTIVATE }, { TAG_DONE } };
    static struct TagItem t[] = { { GA_Left, 16 }, { GA_Top, 30 }, { GA_Width, 100 }, { GA_Height, 27 }, { GA_ID, 5 }, { GA_RelVerify, TRUE }, { GA_Immediate, TRUE }, { ICA_TARGET, ICTARGET_IDCMP }, { TAG_IGNORE, 0 }, { TAG_DONE } };
    struct Screen *s;
    Object *o;

    if (!dt_open()) return 0;
    if (!(s = OpenScreenTagList(NULL, st))) return 0;
    wt[0].ti_Data = (ULONG)s;
    if (!(w = OpenWindowTagList(NULL, wt))) return 0;
    SetAPen(w->RPort, 3); RectFill(w->RPort, 6, 22, 250, 112);

    wr("RAM:a", "First line of it\nsecond \033[1mbold\033[0m ok\nthird\n\tfourth\nfifth, a long line\nsixth\nseventh\n", -1);
    P_SECTION("object");
    o = NewDTObjectA((APTR)"RAM:a", t);
    P_NULL("object", o); if (!o) return 0;
    state(o);
    P_LONG("AddDTObject", AddDTObject(w, NULL, o, -1)); /* laid out by another process: no state yet */
    messages("after add", 60); state(o); hash("before refresh");
    RefreshDTObjectA(o, w, NULL, NULL); messages("after refresh", 60); picture("drawn"); hash("drawn");
    P_LONG("TopVert 1", set1(o, DTA_TopVert, 1, TAG_IGNORE, 0)); messages("after", 20); state(o); picture("scrolled");
    P_LONG("TopHoriz 2", set1(o, DTA_TopHoriz, 2, TAG_IGNORE, 0)); messages("after", 20); state(o); picture("scrolled");
    P_LONG("past the end", set1(o, DTA_TopHoriz, 500, DTA_TopVert, 500)); messages("after", 20); state(o); picture("scrolled");
    P_LONG("back", set1(o, DTA_TopHoriz, 0, DTA_TopVert, 0)); messages("after", 20); state(o); hash("drawn");

    P_SECTION("select");
    selected(o);
    P_LONG("nothing selected, copy", general(o, DTM_COPY)); clip("copied");
    /* DTM_SELECT does nothing: marking is done with the mouse (textmouse.c) */
    P_LONG("DTM_SELECT", select(o, 40, 33, 70, 50)); messages("after", 20); selected(o); hash("selected");
    P_LONG("DTM_CLEARSELECTED", general(o, DTM_CLEARSELECTED)); messages("after", 20); selected(o); hash("cleared");

    P_SECTION("write");
    saved(o, DTWM_RAW, "raw"); saved(o, DTWM_IFF, "IFF");

    P_SECTION("remove");
    P_LONG("RemoveDTObject", RemoveDTObject(w, o)); messages("after", 20);
    DisposeDTObject(o);

    P_SECTION("word wrap");
    SetAPen(w->RPort, 3); RectFill(w->RPort, 6, 22, 250, 112);
    t[8].ti_Tag = TDTA_WordWrap; t[8].ti_Data = TRUE;
    wr("RAM:a", "First line of it\nsecond \033[1mbold\033[0m ok\nthird\nfifth, a long line\nsixth\nseventh\n", -1);   /* no tab: 3.1 loses a letter */
    if ((o = NewDTObjectA((APTR)"RAM:a", t)))
    {
        AddDTObject(w, NULL, o, 0); messages("after add", 60); state(o);
        RefreshDTObjectA(o, w, NULL, NULL); picture("drawn"); lines(o, 20);
        set1(o, GA_Width, 150, GA_Height, 40); RefreshDTObjectA(o, w, NULL, NULL); messages("wider", 60); state(o); lines(o, 20);
        RemoveDTObject(w, o); DisposeDTObject(o);
    }
    CloseWindow(w);
    CloseScreen(s);
    dt_close();
    return 0;
}
