/*
 * Probe (Phase 253): sound.datatype and 8svx.datatype - which files load,
 * the attributes, and what is saved and copied.  3.1 crashes on a rate of 0
 * and reads past a short VHDR.
 */
#include "snd.h"

static void dump(const char *name)
{
    BPTR f = Open((STRPTR)name, MODE_OLDFILE);
    LONG n = 0, i;
    if (f) { n = Read(f, fbuf, 4000); Close(f); DeleteFile((STRPTR)name); }
    probe_s("  file "); probe_dec(n); probe_ch(':');
    for (i = 0; i < n && i < 120; i++)
    {
        if (fbuf[i] >= 32 && fbuf[i] < 127) probe_ch(fbuf[i]); else { probe_ch('<'); probe_hex(fbuf[i], 2); probe_ch('>'); }
    }
    probe_ch('\n');
}

static void save(Object *o)
{
    struct dtWrite m;
    ULONG mode, r;
    for (mode = DTWM_IFF; mode <= DTWM_RAW; mode++)
    {
        BPTR f = Open((STRPTR)"RAM:out", MODE_NEWFILE);
        m.MethodID = DTM_WRITE; m.dtw_GInfo = NULL; m.dtw_FileHandle = f; m.dtw_Mode = mode; m.dtw_AttrList = NULL;
        SetIoErr(0); r = dom(o, &m); Close(f);
        probe_s(mode == DTWM_IFF ? "  write IFF = " : "  write RAW = "); probe_dec(r); probe_s(" IoErr "); probe_dec(IoErr()); probe_ch('\n');
        dump("RAM:out");
    }
    m.MethodID = DTM_WRITE; m.dtw_FileHandle = 0; m.dtw_Mode = DTWM_IFF;
    probe_s("  write without file = "); probe_dec(dom(o, &m)); probe_ch('\n');
}

static Object *load(const char *name, int close)
{
    Object *o;
    SetIoErr(0);
    o = NewDTObjectA((APTR)name, NULL);
    probe_s(name); probe_s(": "); 
    if (!o) { probe_s("NULL, IoErr "); probe_dec(IoErr()); probe_ch('\n'); return NULL; }
    { Class *c = OCLASS(o); for (; c; c = c->cl_Super) { probe_ch(' '); probe_s(c->cl_ID ? (char *)c->cl_ID : "(private)"); } probe_ch('\n'); }
    attrs(o); strings(o);
    if (close) { DisposeDTObject(o); o = NULL; }
    return o;
}

int main(void)
{
    static BYTE data[10] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
    struct TagItem t[8];
    struct VoiceHeader vh = { 6, 4, 2, 8000, 1, 0, 0x8000 }, *pv = NULL;
    Object *o;
    ULONG v = 0, i;

    if (!dt_open()) return 0;
    P_SECTION("memory");
    SetIoErr(0); o = ram(NULL); P_NULL("empty object", o); P_LONG("IoErr", IoErr());
    if (o)
    {
        struct FrameInfo fi; struct dtFrameBox fb; UBYTE *z = (UBYTE *)&fi; struct Gadget *g = (struct Gadget *)o;
        attrs(o); strings(o);
        probe_s("  gadget "); probe_dec(g->LeftEdge); probe_ch(' '); probe_dec(g->TopEdge); probe_ch(' '); probe_dec(g->Width); probe_ch(' '); probe_dec(g->Height); probe_ch(' '); probe_hex(g->Flags, 4); probe_ch(' '); probe_hex(g->Activation, 4); probe_ch('\n');
        probe_s("  methods:");
        { ULONG *m = NULL; get1(o, DTA_Methods, (ULONG *)&m); for (; m && *m != ~0UL; m++) { probe_ch(' '); probe_hex(*m, 4); } } probe_ch('\n');
        probe_s("  triggers:");
        { struct DTMethod *m = NULL; get1(o, DTA_TriggerMethods, (ULONG *)&m); for (; m && m->dtm_Label; m++) { probe_ch(' '); probe_s((char *)m->dtm_Label); probe_ch('/'); probe_s(m->dtm_Command ? (char *)m->dtm_Command : "NULL"); probe_ch('/'); probe_hex(m->dtm_Method, 8); } } probe_ch('\n');
        for (i = 0; i < sizeof(fi); i++) z[i] = 0;
        fb.MethodID = DTM_FRAMEBOX; fb.dtf_GInfo = NULL; fb.dtf_ContentsInfo = fb.dtf_FrameInfo = &fi; fb.dtf_SizeFrameInfo = sizeof(fi); fb.dtf_FrameFlags = 0;
        probe_s("  framebox "); probe_dec(dom(o, &fb)); probe_ch(' '); probe_dec(fi.fri_Dimensions.Width); probe_ch(' '); probe_dec(fi.fri_Dimensions.Height); probe_ch(' '); probe_dec(fi.fri_Dimensions.Depth); probe_ch(' '); probe_hex(fi.fri_Flags, 8); probe_ch('\n');
        save(o);
        sets(o, SDTA_Period, 200); sets(o, SDTA_Volume, 99); sets(o, SDTA_Cycles, 70000); sets(o, SDTA_SignalTask, (ULONG)FindTask(NULL)); sets(o, SDTA_SignalBit, 0x1000); sets(o, SDTA_Continuous, 5);
        attrs(o);
        sets(o, SDTA_Period, 0); sets(o, SDTA_Volume, 64); sets(o, SDTA_Cycles, 0); attrs(o);
        sets(o, SDTA_Period, 50); attrs(o); sets(o, SDTA_Period, 70000); attrs(o);
        sets(o, SDTA_VoiceHeader, (ULONG)&vh); attrs(o); get1(o, SDTA_VoiceHeader, (ULONG *)&pv); P_LONG("  header is a copy", pv != &vh);
        DisposeDTObject(o);
    }
    P_SECTION("a sample");
    { BYTE *s = AllocVec(10, MEMF_CHIP); for (i = 0; i < 10; i++) s[i] = data[i];
      t[0].ti_Tag = SDTA_Sample; t[0].ti_Data = (ULONG)s; t[1].ti_Tag = SDTA_SampleLength; t[1].ti_Data = 10; t[2].ti_Tag = SDTA_Period; t[2].ti_Data = 300;
      t[3].ti_Tag = SDTA_Volume; t[3].ti_Data = 32; t[4].ti_Tag = SDTA_Cycles; t[4].ti_Data = 3; t[5].ti_Tag = DTA_ObjName; t[5].ti_Data = (ULONG)"Mine"; t[6].ti_Tag = TAG_DONE;
      o = ram(t); if (o) { attrs(o); strings(o); get1(o, SDTA_Sample, &v); P_LONG("  the same sample", v == (ULONG)s); save(o); get1(o, SDTA_VoiceHeader, (ULONG *)&pv); if (pv) { *pv = vh; attrs(o); save(o); } DisposeDTObject(o); } }

    P_SECTION("files");
    svx("RAM:plain", 40, 0, 0, 8000, 1, 0, 0x10000, 40, S_TEXTS); o = load("RAM:plain", 0); if (o) { save(o); DisposeDTObject(o); }
    svx("RAM:half", 40, 0, 0, 11025, 1, 0, 0x8000, 40, 0); o = load("RAM:half", 0); if (o) { save(o); DisposeDTObject(o); }
    svx("RAM:novol", 40, 0, 0, 22050, 1, 0, 0, 40, 0); load("RAM:novol", 1);
    svx("RAM:loud", 40, 0, 0, 22050, 1, 0, 0x30000, 40, 0); load("RAM:loud", 1);
    svx("RAM:slow", 40, 0, 0, 20, 1, 0, 0x10000, 40, 0); load("RAM:slow", 1);
    svx("RAM:fast", 40, 0, 0, 44100, 1, 0, 0x10000, 40, 0); load("RAM:fast", 1);
    svx("RAM:repeat", 20, 20, 10, 8363, 1, 0, 0x10000, 40, 0); load("RAM:repeat", 1);
    svx("RAM:octaves", 8, 8, 4, 8363, 2, 0, 0x10000, 48, 0); load("RAM:octaves", 1);
    svx("RAM:short", 40, 0, 0, 8000, 1, 0, 0x10000, 20, 0); load("RAM:short", 1);
    svx("RAM:long", 20, 0, 0, 8000, 1, 0, 0x10000, 40, 0); load("RAM:long", 1);
    svx("RAM:zero", 0, 0, 0, 8000, 1, 0, 0x10000, 40, 0); load("RAM:zero", 1);
    svx("RAM:odd", 31, 0, 0, 8000, 1, 0, 0x10000, 31, 0); load("RAM:odd", 1);
    svx("RAM:fib", 60, 0, 0, 8000, 1, 1, 0x10000, 32, 0); o = load("RAM:fib", 0); if (o) { save(o); DisposeDTObject(o); }
    svx("RAM:comp2", 40, 0, 0, 8000, 1, 2, 0x10000, 40, 0); load("RAM:comp2", 1);
    svx("RAM:stereo", 20, 0, 0, 8000, 1, 0, 0x10000, 40, S_STEREO); load("RAM:stereo", 1);
    svx("RAM:right", 40, 0, 0, 8000, 1, 0, 0x10000, 40, S_RIGHT); load("RAM:right", 1);
    svx("RAM:novhdr", 0, 0, 0, 0, 0, 0, 0, 40, S_NOVHDR); load("RAM:novhdr", 1);
    svx("RAM:nobody", 40, 0, 0, 8000, 1, 0, 0x10000, 0, S_NOBODY); load("RAM:nobody", 1);
    svx("RAM:empty", 0, 0, 0, 8000, 1, 0, 0x10000, 0, 0); load("RAM:empty", 1);
    svx("RAM:trunc", 40, 0, 0, 8000, 1, 0, 0x10000, 40, S_TRUNC); load("RAM:trunc", 1);
    svx("RAM:body1", 40, 0, 0, 8000, 1, 0, 0x10000, 40, S_BODY1); load("RAM:body1", 1);

    P_SECTION("clipboard");
    o = load("RAM:half", 0);
    if (o)
    {
        struct dtGeneral g;
        g.MethodID = DTM_COPY; g.dtg_GInfo = NULL; P_LONG("copy", dom(o, &g)); DisposeDTObject(o);
        t[0].ti_Tag = DTA_SourceType; t[0].ti_Data = DTST_CLIPBOARD; t[1].ti_Tag = TAG_DONE;
        SetIoErr(0); o = NewDTObjectA((APTR)0, t); P_NULL("from the clipboard", o); if (o) { attrs(o); DisposeDTObject(o); } else P_LONG("IoErr", IoErr());
    }
    dt_close();
    return 0;
}
