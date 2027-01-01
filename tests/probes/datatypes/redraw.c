/*
 * Probe (Phase 253): which attributes make a text and a picture object draw
 * itself when OM_SET or OM_UPDATE brings them, changed or not. MultiView
 * shows a text by nothing but an OM_UPDATE with the scroll values the object
 * already has.
 */
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"

static int lx, ty, gw, gh;

static void one(Object *o, const char *what, ULONG method, struct TagItem *t, BOOL info)
{
    struct opUpdate u;
    int x, y, left = 0;
    LONG r;

    SetAPen(w->RPort, 3); SetDrMd(w->RPort, JAM1); w->RPort->Mask = 0xff;
    RectFill(w->RPort, lx, ty, lx + gw - 1, ty + gh - 1);
    u.MethodID = method; u.opu_AttrList = t; u.opu_GInfo = NULL; u.opu_Flags = 0;
    r = info ? DoGadgetMethodA((struct Gadget *)o, w, NULL, (Msg)&u) : dom(o, &u);
    Delay(10);
    for (y = ty; y < ty + gh; y += 2) for (x = lx; x < lx + gw; x += 2) left += ReadPixel(w->RPort, x, y) == 3;
    probe_s("  "); probe_s(what);
    probe_s(method == OM_SET ? " set" : method == OM_UPDATE ? " update" : " notify");
    if (!info) probe_s(" without info");
    probe_s(" returns "); probe_dec(r);
    probe_s(left * 4 > gw * gh * 9 / 10 ? " nothing drawn" : " drawn"); probe_ch('\n');
}

static void all(Object *o)
{
    static const ULONG tg[] = { DTA_TopVert, DTA_VisibleVert, DTA_TotalVert, DTA_TopHoriz, DTA_VisibleHoriz, DTA_TotalHoriz, DTA_VertUnit, DTA_HorizUnit,
                                DTA_Sync, DTA_Busy, DTA_Title, GA_ID, DTA_Data, DTA_NominalVert, 0 };
    static const char *nm[] = { "TopVert", "VisibleVert", "TotalVert", "TopHoriz", "VisibleHoriz", "TotalHoriz", "VertUnit", "HorizUnit",
                                "Sync", "Busy", "Title", "GA_ID", "Data", "NominalVert" };
    struct TagItem t[12];
    int i, k;

    for (i = 0; tg[i]; i++)
    {
        ULONG v = 0;
        get1(o, tg[i], &v);
        if (tg[i] == GA_ID) v = 5;
        for (k = 0; k < 2; k++)
        {
            t[0].ti_Tag = tg[i]; t[0].ti_Data = v; t[1].ti_Tag = TAG_DONE;
            one(o, nm[i], k ? OM_UPDATE : OM_SET, t, TRUE);
        }
    }
    t[0].ti_Tag = DTA_Sync; t[0].ti_Data = TRUE; t[1].ti_Tag = TAG_DONE;
    one(o, "Sync 1", OM_SET, t, TRUE); one(o, "Sync 1", OM_UPDATE, t, TRUE); one(o, "Sync 1", OM_UPDATE, t, FALSE);
    t[0].ti_Tag = TAG_DONE;
    one(o, "no attribute", OM_SET, t, TRUE); one(o, "no attribute", OM_UPDATE, t, TRUE);
    t[0].ti_Tag = GA_ID; t[0].ti_Data = 0;
    for (i = 0; i < 6; i++) { ULONG v = 0; get1(o, tg[i], &v); t[i + 1].ti_Tag = tg[i]; t[i + 1].ti_Data = v; }
    t[7].ti_Tag = TAG_DONE;
    one(o, "all scroll values", OM_SET, t, TRUE); one(o, "all scroll values", OM_UPDATE, t, TRUE); one(o, "all scroll values", OM_UPDATE, t, FALSE);
    t[0].ti_Tag = DTA_TopVert; t[0].ti_Data = 1; t[1].ti_Tag = TAG_DONE;
    one(o, "TopVert 1", OM_SET, t, TRUE); one(o, "TopVert 1 again", OM_SET, t, TRUE);
    t[0].ti_Data = 0;
    one(o, "TopVert 0", OM_UPDATE, t, TRUE); one(o, "TopVert 0 again", OM_UPDATE, t, TRUE);
    t[0].ti_Tag = DTA_TopHoriz; t[0].ti_Data = 2;
    one(o, "TopHoriz 2", OM_UPDATE, t, TRUE); t[0].ti_Data = 0; one(o, "TopHoriz 0", OM_SET, t, TRUE);
    t[0].ti_Tag = DTA_VisibleVert; t[0].ti_Data = 2; one(o, "VisibleVert 2", OM_SET, t, TRUE);
    t[0].ti_Tag = DTA_TotalVert; t[0].ti_Data = 3; one(o, "TotalVert 3", OM_SET, t, TRUE);
}

/* an object that was laid out and not drawn since */
static void fresh(Object *o)
{
    static const ULONG tg[] = { DTA_Sync, DTA_VertUnit, DTA_VisibleVert, DTA_TotalVert, DTA_TotalHoriz, DTA_VisibleHoriz, DTA_TopHoriz, DTA_TopVert, 0 };
    static const char *nm[] = { "Sync", "VertUnit", "VisibleVert", "TotalVert", "TotalHoriz", "VisibleHoriz", "TopHoriz", "TopVert" };
    struct TagItem t[2];
    int i;

    t[1].ti_Tag = TAG_DONE;
    for (i = 0; tg[i]; i++)
    {
        ULONG v = 0;
        get1(o, tg[i], &v);
        t[0].ti_Tag = tg[i]; t[0].ti_Data = v;
        one(o, nm[i], OM_UPDATE, t, TRUE);
    }
    one(o, "TopVert again", OM_UPDATE, t, TRUE);
}

static void relayout(Object *o)
{
    set1(o, GA_Width, 104, TAG_IGNORE, 0);
    RefreshDTObjectA(o, w, NULL, NULL); messages("relayout by size", 60);
}

int main(void)
{
    static UWORD pens[] = { ~0 };
    static struct TagItem st[] = { { SA_Width, 640 }, { SA_Height, 200 }, { SA_Depth, 2 }, { SA_DisplayID, 0x8000 }, { SA_Pens, (ULONG)pens }, { TAG_DONE } };
    static struct TagItem wt[] = { { WA_CustomScreen, 0 }, { WA_Top, 20 }, { WA_Width, 260 }, { WA_Height, 120 }, { WA_IDCMP, IDCMP_IDCMPUPDATE | IDCMP_REFRESHWINDOW }, { WA_Flags, WFLG_ACTIVATE }, { TAG_DONE } };
    static struct TagItem t[] = { { GA_Left, 16 }, { GA_Top, 30 }, { GA_Width, 100 }, { GA_Height, 40 }, { GA_ID, 5 }, { ICA_TARGET, ICTARGET_IDCMP }, { TAG_DONE } };
    struct Screen *s;
    Object *o;
    int k;

    if (!dt_open()) return 0;
    if (!(s = OpenScreenTagList(NULL, st))) return 0;
    wt[0].ti_Data = (ULONG)s;
    if (!(w = OpenWindowTagList(NULL, wt))) return 0;
    wr("RAM:a", "First line of it\nsecond line of it\nthird line of it\nfourth\nfifth, a long line\nsixth\nseventh\neighth\nninth\n", -1);
    ilbm("RAM:a.iff", 120, 90, 3, 1, 0, 0, 0);
    for (k = 0; k < 2; k++)
    {
        struct IBox *b = NULL;
        P_SECTION(k ? "picture" : "text");
        o = NewDTObjectA(k ? (APTR)"RAM:a.iff" : (APTR)"RAM:a", t);
        P_NULL("object", o); if (!o) continue;
        AddDTObject(w, NULL, o, -1); messages("after add", 60);
        get1(o, DTA_Domain, (ULONG *)&b);
        lx = b->Left; ty = b->Top; gw = b->Width; gh = b->Height;
        fresh(o); state(o);
        RefreshDTObjectA(o, w, NULL, NULL); Delay(10);
        all(o);
        relayout(o); state(o); fresh(o);
        messages("after all", 60); state(o);
        RemoveDTObject(w, o); DisposeDTObject(o);
    }
    P_SECTION("text, each attribute on a new object");
    {
        static const ULONG tg[] = { DTA_TopVert, DTA_TotalVert, DTA_TopHoriz, DTA_VisibleHoriz, DTA_TotalHoriz, DTA_Busy, DTA_Title, TDTA_WordWrap, 0 };
        static const char *nm[] = { "TopVert", "TotalVert", "TopHoriz", "VisibleHoriz", "TotalHoriz", "Busy", "Title", "WordWrap" };
        for (k = 0; tg[k]; k++)
        {
            struct TagItem u[2];
            ULONG v = 0;
            if (!(o = NewDTObjectA((APTR)"RAM:a", t))) break;
            AddDTObject(w, NULL, o, -1); Delay(40);
            get1(o, tg[k], &v);
            u[0].ti_Tag = tg[k]; u[0].ti_Data = v; u[1].ti_Tag = TAG_DONE;
            one(o, nm[k], OM_UPDATE, u, TRUE); one(o, nm[k], OM_UPDATE, u, TRUE);
            RemoveDTObject(w, o); DisposeDTObject(o);
        }
    }
    CloseWindow(w); CloseScreen(s); dt_close();
    return 0;
}
