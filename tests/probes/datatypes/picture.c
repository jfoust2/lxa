/*
 * Probe (Phase 253): picture objects of datatypes.library - the class
 * chain, the attributes before and after the layout, DTM_FRAMEBOX, the
 * remapped bitmap and the errors of broken files.
 */
#include "dtprobe.h"

static const struct { ULONG tag; const char *name; char kind; } attrs[] =
{   /* kind: d number, x hex, s string, p pointer, w word */
    { DTA_TextAttr, "TextAttr", 'p' }, { DTA_TopVert, "TopVert", 'd' }, { DTA_VisibleVert, "VisibleVert", 'd' },
    { DTA_TotalVert, "TotalVert", 'd' }, { DTA_VertUnit, "VertUnit", 'd' }, { DTA_TopHoriz, "TopHoriz", 'd' },
    { DTA_VisibleHoriz, "VisibleHoriz", 'd' }, { DTA_TotalHoriz, "TotalHoriz", 'd' }, { DTA_HorizUnit, "HorizUnit", 'd' },
    { DTA_NodeName, "NodeName", 's' }, { DTA_Title, "Title", 's' }, { DTA_TriggerMethods, "TriggerMethods", 'p' },
    { DTA_Data, "Data", 'p' }, { DTA_TextFont, "TextFont", 'p' }, { DTA_Methods, "Methods", 'p' },
    { DTA_PrinterStatus, "PrinterStatus", 'd' }, { DTA_PrinterProc, "PrinterProc", 'p' }, { DTA_LayoutProc, "LayoutProc", 'p' },
    { DTA_Busy, "Busy", 'd' }, { DTA_Sync, "Sync", 'd' }, { DTA_BaseName, "BaseName", 's' }, { DTA_GroupID, "GroupID", 'x' },
    { DTA_ErrorLevel, "ErrorLevel", 'd' }, { DTA_ErrorNumber, "ErrorNumber", 'd' }, { DTA_ErrorString, "ErrorString", 's' },
    { DTA_Conductor, "Conductor", 's' }, { DTA_ControlPanel, "ControlPanel", 'd' }, { DTA_Immediate, "Immediate", 'd' }, { DTA_Repeat, "Repeat", 'd' },
    { DTA_Name, "Name", 's' }, { DTA_SourceType, "SourceType", 'd' }, { DTA_Handle, "Handle", 'p' }, { DTA_DataType, "DataType", 'p' },
    { DTA_Domain, "Domain", 'p' }, { DTA_ObjName, "ObjName", 's' }, { DTA_ObjAuthor, "ObjAuthor", 's' }, { DTA_ObjAnnotation, "ObjAnnotation", 's' },
    { DTA_ObjCopyright, "ObjCopyright", 's' }, { DTA_ObjVersion, "ObjVersion", 's' }, { DTA_ObjectID, "ObjectID", 'd' }, { DTA_UserData, "UserData", 'd' },
    { DTA_FrameInfo, "FrameInfo", 'p' }, { DTA_SelectDomain, "SelectDomain", 'p' }, { DTA_TotalPVert, "TotalPVert", 'd' }, { DTA_TotalPHoriz, "TotalPHoriz", 'd' },
    { DTA_NominalVert, "NominalVert", 'd' }, { DTA_NominalHoriz, "NominalHoriz", 'd' },
    { PDTA_ModeID, "ModeID", 'x' }, { PDTA_BitMapHeader, "BitMapHeader", 'p' }, { PDTA_BitMap, "BitMap", 'p' }, { PDTA_ColorRegisters, "ColorRegisters", 'p' },
    { PDTA_CRegs, "CRegs", 'p' }, { PDTA_GRegs, "GRegs", 'p' }, { PDTA_ColorTable, "ColorTable", 'p' }, { PDTA_ColorTable2, "ColorTable2", 'p' },
    { PDTA_Allocated, "Allocated", 'd' }, { PDTA_NumColors, "NumColors", 'd' }, { PDTA_NumAlloc, "NumAlloc", 'd' }, { PDTA_Remap, "Remap", 'd' },
    { PDTA_Screen, "Screen", 'p' }, { PDTA_FreeSourceBitMap, "FreeSourceBitMap", 'd' }, { PDTA_Grab, "Grab", 'p' }, { PDTA_DestBitMap, "DestBitMap", 'p' },
    { PDTA_ClassBitMap, "ClassBitMap", 'p' }, { PDTA_NumSparse, "NumSparse", 'd' }, { PDTA_SparseTable, "SparseTable", 'p' },
    { GA_Width, "GA_Width", 'd' }, { GA_Height, "GA_Height", 'd' }, { GA_ID, "GA_ID", 'd' }, { ICA_TARGET, "ICA_TARGET", 'p' },
    { 0, NULL, 0 }
};

static void show_attrs(Object *o)
{
    int i;
    for (i = 0; attrs[i].tag; i++)
    {
        ULONG v = 0x5eadbeef, n = get1(o, attrs[i].tag, &v);
        if (attrs[i].tag == PDTA_Allocated) continue;    /* a pointer */
        probe_s("  "); probe_s(attrs[i].name); probe_s(": "); probe_dec(n); probe_ch(' ');
        if (v == 0x5eadbeef) probe_s("untouched");
        else if (attrs[i].kind == 'd') probe_dec(v);
        else if (attrs[i].kind == 'x') probe_hex(v, 8);
        else if (attrs[i].kind == 's') probe_s((char *)v);
        else probe_s(v ? "set" : "NULL");
        probe_ch('\n');
    }
}

static void show_class(Object *o)
{
    Class *c = OCLASS(o);
    probe_s("  classes:");
    while (c)
    {
        probe_ch(' ');
        probe_s(c->cl_ID ? (char *)c->cl_ID : "(private)");
        c = c->cl_Super;
    }
    probe_ch('\n');
    probe_s("  gadget:"); 
    {
        struct Gadget *g = (struct Gadget *)o;
        probe_ch(' '); probe_dec(g->LeftEdge); probe_ch(' '); probe_dec(g->TopEdge); probe_ch(' '); probe_dec(g->Width); probe_ch(' '); probe_dec(g->Height);
        probe_s(" flags "); probe_hex(g->Flags, 4); probe_s(" act "); probe_hex(g->Activation, 4); probe_s(" type "); probe_hex(g->GadgetType, 4);
        probe_s(g->SpecialInfo ? " special\n" : " no special\n");
    }
}

static void show_methods(Object *o)
{
    ULONG *m = GetDTMethods(o);
    struct DTMethod *t = GetDTTriggerMethods(o);
    probe_s("  methods:");
    if (!m) probe_s(" NULL");
    else for (; *m != ~0UL; m++) { probe_ch(' '); probe_hex(*m, 3); }
    probe_s("\n  triggers:");
    if (!t) probe_s(" NULL");
    else for (; t->dtm_Label || t->dtm_Command; t++) { probe_ch(' '); probe_s((char *)t->dtm_Label); probe_ch('/'); probe_s((char *)t->dtm_Command); probe_ch('/'); probe_dec(t->dtm_Method); }
    probe_ch('\n');
}

static void show_frame(Object *o)
{
    struct FrameInfo fi;
    struct dtFrameBox fb;
    UBYTE *p = (UBYTE *)&fi;
    ULONG r;
    int i;
    for (i = 0; i < (int)sizeof fi; i++) p[i] = 0;
    fb.MethodID = DTM_FRAMEBOX; fb.dtf_GInfo = NULL; fb.dtf_ContentsInfo = &fi; fb.dtf_FrameInfo = &fi;
    fb.dtf_SizeFrameInfo = sizeof fi; fb.dtf_FrameFlags = 0;
    r = dom(o, &fb);
    probe_s(r ? "  framebox:" : "  no framebox:");
    probe_s(" res "); probe_dec(fi.fri_Resolution.x); probe_ch('x'); probe_dec(fi.fri_Resolution.y);
    probe_s(" bits "); probe_dec(fi.fri_RedBits); probe_ch(' '); probe_dec(fi.fri_GreenBits); probe_ch(' '); probe_dec(fi.fri_BlueBits);
    probe_s(" size "); probe_dec(fi.fri_Dimensions.Width); probe_ch(' '); probe_dec(fi.fri_Dimensions.Height); probe_ch(' '); probe_dec(fi.fri_Dimensions.Depth);
    probe_s(fi.fri_Screen ? " screen" : ""); probe_s(fi.fri_ColorMap ? " cm" : "");
    probe_s(" flags "); probe_hex(fi.fri_Flags, 8); probe_ch('\n');
}

int main(void)
{
    Object *o;
    struct Screen *s;
    static UWORD pens[] = { ~0 };
    static struct ColorSpec cols[] = { {0,10,10,10},{1,0,0,0},{2,15,15,15},{3,6,8,11},{-1,0,0,0} };
    static struct TagItem st[] = { { SA_Width, 320 }, { SA_Height, 200 }, { SA_Depth, 5 }, { SA_SharePens, 1 }, { SA_Pens, (ULONG)pens }, { SA_Colors, (ULONG)cols }, { SA_Quiet, 1 }, { TAG_DONE } };

    if (!dt_open()) return 0;
    ilbm("RAM:a.iff", 40, 20, 3, 1, 0, 0, F_TEXTS | F_GRAB);

    P_SECTION("a new object");
    o = mk("RAM:a.iff", 0, 0, 0, 0, TAG_DONE, 0);
    if (o)
    {
        show_class(o); show_attrs(o); show_methods(o); show_bmhd(o); show_colors(o); show_frame(o); show_maps(o, 40, 20);
        P_SECTION("laid out without a screen");
        P_HEX("proclayout", proclayout(o));
        show_attrs(o); show_colors(o); show_frame(o); show_maps(o, 40, 20);
        DisposeDTObject(o);
    }

    P_SECTION("remapped to a screen");
    s = OpenScreenTagList(NULL, st);
    if (s)
    {
        o = mk("RAM:a.iff", PDTA_Remap, 1, PDTA_Screen, (ULONG)s, OBP_Precision, PRECISION_IMAGE);
        if (o)
        {
            P_HEX("proclayout", proclayout(o));
            show_attrs(o); show_colors(o); show_frame(o); show_maps(o, 40, 20);
            P_HEX("again", proclayout(o));
            DisposeDTObject(o);
        }
        P_SECTION("remap off");
        o = mk("RAM:a.iff", PDTA_Remap, 0, PDTA_Screen, (ULONG)s, TAG_DONE, 0);
        if (o) { P_HEX("proclayout", proclayout(o)); show_colors(o); show_maps(o, 40, 20); DisposeDTObject(o); }
        P_SECTION("source freed");
        o = mk("RAM:a.iff", PDTA_FreeSourceBitMap, 1, PDTA_Screen, (ULONG)s, TAG_DONE, 0);
        if (o) { P_HEX("proclayout", proclayout(o)); show_colors(o); show_maps(o, 40, 20); DisposeDTObject(o); }
        CloseScreen(s);
    }

    P_SECTION("broken files");
    ilbm("RAM:nobody", 40, 20, 3, 1, 0, 0, F_NOBODY);
    ilbm("RAM:nocmap", 40, 20, 3, 1, 0, 0, F_NOCMAP);
    ilbm("RAM:trunc", 40, 20, 3, 1, 0, 0, F_TRUNC);
    ilbm("RAM:nobmhd", 40, 20, 3, 1, 0, 0, F_NOBMHD);
    ilbm("RAM:comp9", 40, 20, 3, 0, 0, 0, 0); fbuf[20 + 10] = 9; { BPTR f = Open("RAM:comp9", MODE_NEWFILE); Write(f, fbuf, flen); Close(f); }
    { static const char *const n[] = { "RAM:nobody", "RAM:nocmap", "RAM:trunc", "RAM:nobmhd", "RAM:comp9", "RAM:missing", NULL };
      int i;
      for (i = 0; n[i]; i++)
      {
          o = mk(n[i], 0, 0, 0, 0, TAG_DONE, 0);
          if (o) { show_colors(o); show_maps(o, 40, 20); DisposeDTObject(o); }
      } }

    P_SECTION("frame sizes");
    { static const WORD ws[] = { 1, 16, 17, 63, 64, 65, 100, 129, 320 }; int i;
      for (i = 0; i < 9; i++) { ilbm("RAM:w.iff", ws[i], 5, 2, 1, 0, 0, 0); P_LONG("width", ws[i]); o = mk("RAM:w.iff", 0, 0, 0, 0, TAG_DONE, 0); if (o) { show_frame(o); DisposeDTObject(o); } } }

    P_SECTION("another group");
    { struct TagItem t[2]; t[0].ti_Tag = DTA_GroupID; t[0].ti_Data = GID_TEXT; t[1].ti_Tag = TAG_DONE;
      SetIoErr(0); o = NewDTObjectA((APTR)"RAM:a.iff", t); P_NULL("text from a picture", o); P_LONG("IoErr", IoErr()); if (o) DisposeDTObject(o); }

    P_SECTION("a picture from memory");
    { struct TagItem t[3]; t[0].ti_Tag = DTA_SourceType; t[0].ti_Data = DTST_RAM; t[1].ti_Tag = DTA_GroupID; t[1].ti_Data = GID_PICTURE; t[2].ti_Tag = TAG_DONE;
      SetIoErr(0); o = NewDTObjectA(NULL, t); P_NULL("object", o); P_LONG("IoErr", IoErr());
      if (o) { show_class(o); show_attrs(o); show_methods(o); DisposeDTObject(o); } }
    dt_close();
    return 0;
}
