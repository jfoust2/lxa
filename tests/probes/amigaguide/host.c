/*
 * Probe (Phase 254): pages a program supplies itself - AddAmigaGuideHostA()
 * and the methods its hook gets.
 * rdd: time 120
 */
#define AG_INPUT
#include "ag.h"

static APTR h;
static char logbuf[8000]; static int ll;
static void ls(const char *s) { if (!s) s = "NULL"; while (*s && ll < 7990) logbuf[ll++] = *s++; logbuf[ll] = 0; }
static void ln(ULONG v) { char t[12]; int i = 0; do t[i++] = '0' + v % 10; while (v /= 10); while (i) { char c[2] = { t[--i], 0 }; ls(c); } }
static void la(struct TagItem *t) { while (t && t->ti_Tag != TAG_DONE) { ls(" "); ln(t->ti_Tag - HTNA_Dummy); ls(t->ti_Data ? "=set" : "=0"); t++; } }
static void lo(APTR o) { const char *n = "myhost"; UBYTE *s = o; int i = 0; if (o) while (n[i] && s[i] == n[i]) i++; ls(!o ? " object NULL" : n[i] ? " object" : " object name"); }
static int mode;
static char doc[] = "dynamic page\nwith @{\"two\" link two} link\n";

static ULONG __saveds host(register struct Hook *hk __asm("a0"), register APTR obj __asm("a2"), register ULONG *m __asm("a1"))
{
    ls("  hook "); ln(*m); lo(obj);
    if (*m == HM_FINDNODE)
    {
        struct opFindHost *f = (struct opFindHost *)m;         ls(" find \""); ls(f->ofh_Node); ls("\" attributes"); la(f->ofh_Attrs); ls(" toc "); ls(f->ofh_TOC); ls(" title "); ls(f->ofh_Title); ls(" next "); ls(f->ofh_Next); ls(" prev "); ls(f->ofh_Prev); ls("\n");
        if (f->ofh_Node && (f->ofh_Node[0] == 'd' || f->ofh_Node[0] == 'D')) { f->ofh_Title = (STRPTR)"Dynamic title"; f->ofh_TOC = (STRPTR)"two"; f->ofh_Next = (STRPTR)"dyn2"; f->ofh_Prev = (STRPTR)"long"; return TRUE; }
        return f->ofh_Node && f->ofh_Node[0] == 'M' && f->ofh_Node[1] == 'a';        /* without this it cannot be added */
    }
    if (*m == HM_OPENNODE || *m == HM_CLOSENODE)
    {
        struct opNodeIO *o = (struct opNodeIO *)m;         ls(*m == HM_OPENNODE ? " open \"" : " close \""); ls(o->onm_Node); ls("\" attributes"); la(o->onm_Attrs); ls(" file "); ls(o->onm_FileName); ls(o->onm_DocBuffer ? " buffer set" : " buffer NULL"); ls(" length "); ln(o->onm_BuffLen); ls(" flags "); ln(o->onm_Flags); ls("\n");
        if (*m == HM_OPENNODE)
        {
            if (o->onm_Node && o->onm_Node[3] == '4') return FALSE;
            if (o->onm_Node && o->onm_Node[3] == '5') { o->onm_FileName = (STRPTR)"RAM:plain.txt"; return TRUE; }
            o->onm_DocBuffer = (STRPTR)doc; o->onm_BuffLen = sizeof(doc) - 1; o->onm_Flags = mode;
        }
        return TRUE;
    }
    ls("\n");
    return 0;
}

static void cmd(const char *c) { ll = 0; SendAmigaGuideCmdA(h, (STRPTR)c, NULL); Delay(60); state(c); msgs(h, " ", 2); logbuf[ll] = 0; probe_s(logbuf); }

/* from a host's page 3.1 opens the next one without asking for it first */
static void quiet(const char *c) { SendAmigaGuideCmdA(h, (STRPTR)c, NULL); Delay(60); msgs(h, " ", 2); }

static void one(const char *what, struct NewAmigaGuide *n, const char *c)
{
    probe_s("== "); probe_s(what); probe_ch('\n'); ll = 0;
    h = OpenAmigaGuideAsyncA(n, NULL); if (!h) { probe_s("NULL\n"); return; }
    msgs(h, "opened", 60); probe_s(logbuf); if (c) cmd(c); cmd("LINK dyn2"); CloseAmigaGuide(h); Delay(10);
}

int main(void)
{
    struct Hook hook = { { 0 } };
    struct NewAmigaGuide z = { 0 }, n; LONG hh = 0;

    begin(); input_open(); wr("RAM:plain.txt", "plain\ntext\n"); wr("RAM:v.guide", "@database v\n@help h\n@node other\nv other\n@endnode\n@node h\n@endnode\n");
    hook.h_Entry = (ULONG (*)())host;
    probe_s("add "); hh = (LONG)AddAmigaGuideHostA(&hook, (STRPTR)"myhost", NULL); probe_s(hh ? "set\n" : "NULL\n"); probe_s(logbuf);
    { struct AmigaGuideHost *a = (struct AmigaGuideHost *)hh; if (a) { probe_s(a->agh_Dispatcher.h_Entry == hook.h_Entry ? "hook copied" : "hook elsewhere"); probe_s(" flags "); probe_hex(a->agh_Flags, 8); probe_s(" count "); probe_dec(a->agh_UseCnt); probe_ch('\n'); } }
    ll = 0; probe_s("the same name again "); probe_s(AddAmigaGuideHostA(&hook, (STRPTR)"myhost", NULL) ? "set\n" : "NULL\n"); probe_s(logbuf);
    z.nag_Name = (STRPTR)"RAM:t.guide"; z.nag_BaseName = (STRPTR)"AGTest";
    n = z; one("plain", &n, "LINK dyn1");
    n = z; n.nag_Node = (STRPTR)"dyn1"; one("node dyn1", &n, NULL);
    n = z; n.nag_Name = (STRPTR)"myhost"; one("the host's name", &n, "LINK dyn1");
    n = z; h = OpenAmigaGuideAsyncA(&n, NULL); msgs(h, "opened", 60);
    for (mode = 0; mode < 33; mode += mode < 8 ? 8 : 24)
    {
        P_LONG("flags", mode);
        cmd("LINK two"); cmd("LINK dyn1"); if (!mode) { quiet("LINK dyn2"); quiet("LINK dyn1"); } ll = 0; key(0x39, 1); Delay(50); state("next"); probe_s(logbuf); cmd("LINK dyn1"); cmd("LINK two"); ll = 0;
    }
    mode = 0; cmd("LINK myhost/Dyn3"); cmd("LINK myhost/two"); cmd("LINK nowhere"); cmd("LINK dyn6 3"); cmd("LINK dyn6/rest");
    P_LONG("remove while in use", RemoveAmigaGuideHostA((APTR)hh, NULL)); ll = 0; CloseAmigaGuide(h); Delay(10); probe_s("closed\n"); probe_s(logbuf);
    ll = 0; P_LONG("remove", RemoveAmigaGuideHostA((APTR)hh, NULL)); probe_s(logbuf);
    return 0;
}
