/* snd.h - shared helpers of the sound data type probes (Phase 253) */
#include "dtprobe.h"
#include <datatypes/soundclass.h>
#include <clib/dos_protos.h>

#define S_NOVHDR  1
#define S_NOBODY  2
#define S_TEXTS   4
#define S_TRUNC   8      /* the BODY chunk says more than the file has */
#define S_STEREO 16
#define S_RIGHT  32
#define S_BODY1  64      /* BODY before VHDR */
#define S_SHORTV 128     /* a VHDR of 12 bytes */

/* an 8SVX file with n bytes of body: a ramp */
static void svx(const char *name, ULONG one, ULONG rep, ULONG cyc, int rate, int oct, int comp, ULONG vol, LONG n, int flags)
{
    LONG i;
    flen = 0;
    bid("FORM"); b4(0); bid("8SVX");
    if (flags & S_TEXTS)
    {
        copen("NAME"); for (i = 0; "A sound"[i]; i++) b1("A sound"[i]); cclose();
        copen("AUTH"); for (i = 0; "Somebody"[i]; i++) b1("Somebody"[i]); cclose();
        copen("ANNO"); for (i = 0; "A note"[i]; i++) b1("A note"[i]); cclose();
        copen("(c) "); for (i = 0; "Nobody"[i]; i++) b1("Nobody"[i]); cclose();
        copen("FVER"); for (i = 0; "$VER: snd 1.2"[i]; i++) b1("$VER: snd 1.2"[i]); cclose();
    }
    if (flags & S_BODY1) { copen("BODY"); for (i = 0; i < n; i++) b1(i * 7); cclose(); }
    if (!(flags & S_NOVHDR))
    {
        copen("VHDR"); b4(one); b4(rep); b4(cyc);
        if (!(flags & S_SHORTV)) { b2(rate); b1(oct); b1(comp); b4(vol); }
        cclose();
    }
    if (flags & S_STEREO) { copen("CHAN"); b4(6); cclose(); }
    if (flags & S_RIGHT) { copen("CHAN"); b4(4); cclose(); }
    if (!(flags & (S_NOBODY | S_BODY1)))
    {
        copen("BODY"); for (i = 0; i < n; i++) b1(comp && i < 2 ? 0 : i * 7);
        cclose();
        if (flags & S_TRUNC) fbuf[chunk + 2] += 4;
    }
    fput(name);
}

static void hash(const char *what, const UBYTE *p, ULONG n)
{
    ULONG h = 2166136261UL, i;
    probe_s(what); 
    if (!p) { probe_s(" NULL"); return; }
    for (i = 0; i < n; i++) { h ^= p[i]; h *= 16777619UL; }
    probe_ch(' '); probe_hex(h, 8); probe_s(" :");
    for (i = 0; i < n && i < 12; i++) { probe_ch(' '); probe_hex(p[i], 2); }
}

static void attrs(Object *o)
{
    static const struct { ULONG t; const char *n; } a[] = { { SDTA_Period, "period" }, { SDTA_Volume, "volume" }, { SDTA_Cycles, "cycles" },
        { SDTA_SampleLength, "length" }, { SDTA_SignalTask, "task" }, { SDTA_SignalBit, "signal" }, { SDTA_Continuous, "continuous" },
        { DTA_NominalHoriz, "nomh" }, { DTA_NominalVert, "nomv" } };
    ULONG v, i, n;
    struct VoiceHeader *h = NULL;
    probe_s(" ");
    for (i = 0; i < 9; i++)
    {
        v = 0x5a5a5a5a; n = get1(o, a[i].t, &v);
        probe_ch(' '); probe_s(a[i].n); probe_ch('='); probe_dec(n); probe_ch(':');
        if (v == 0x5a5a5a5a) probe_s("unset"); else if (a[i].t == SDTA_SignalTask) probe_s(v ? "set" : "0"); else probe_dec(v);
    }
    probe_ch('\n');
    n = get1(o, SDTA_VoiceHeader, (ULONG *)&h);
    if (h)
    {
        probe_s("  header "); probe_dec(n); probe_s(": "); probe_dec(h->vh_OneShotHiSamples); probe_ch(' '); probe_dec(h->vh_RepeatHiSamples); probe_ch(' ');
        probe_dec(h->vh_SamplesPerHiCycle); probe_s(" rate "); probe_dec(h->vh_SamplesPerSec); probe_s(" oct "); probe_dec(h->vh_Octaves);
        probe_s(" comp "); probe_dec(h->vh_Compression); probe_s(" vol "); probe_hex(h->vh_Volume, 8); probe_ch('\n');
    }
    else probe_s("  header NULL\n");
    v = 0; get1(o, SDTA_Sample, &v); n = 0; get1(o, SDTA_SampleLength, &n);
    hash("  sample", (UBYTE *)v, n);
    probe_s(v && !(TypeOfMem((APTR)v) & MEMF_CHIP) ? " (fast)\n" : v ? " (chip)\n" : "\n");
}

static void strings(Object *o)
{
    static const ULONG t[] = { DTA_Name, DTA_ObjName, DTA_ObjAuthor, DTA_ObjAnnotation, DTA_ObjCopyright, DTA_ObjVersion };
    ULONG v, i;
    probe_s("  strings:");
    for (i = 0; i < 6; i++) { v = 0; get1(o, t[i], &v); probe_s(" \""); probe_s(v ? (char *)v : "NULL"); probe_ch('"'); }
    probe_ch('\n');
}

static Object *ram(struct TagItem *more)
{
    struct TagItem t[3];
    t[0].ti_Tag = DTA_SourceType; t[0].ti_Data = DTST_RAM; t[1].ti_Tag = DTA_GroupID; t[1].ti_Data = GID_SOUND;
    t[2].ti_Tag = more ? TAG_MORE : TAG_DONE; t[2].ti_Data = (ULONG)more;
    return NewDTObjectA((APTR)"memory", t);
}

static ULONG trig(Object *o, struct GadgetInfo *gi, ULONG fn)
{
    struct dtTrigger m;
    m.MethodID = DTM_TRIGGER; m.dtt_GInfo = gi; m.dtt_Function = fn; m.dtt_Data = NULL;
    return dom(o, &m);
}

static void sets(Object *o, ULONG tag, ULONG v)
{
    struct TagItem t[2];
    t[0].ti_Tag = tag; t[0].ti_Data = v; t[1].ti_Tag = TAG_DONE;
    SetDTAttrsA(o, NULL, NULL, t);
}
