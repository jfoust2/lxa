/*
 * Probe (Phase 254): cross reference tables, the lock on the library and
 * SetAmigaGuideAttrsA().
 * rdd: time 120
 */
#define AG_INPUT
#include "ag.h"

static APTR h;
static void cmd(const char *c) { SendAmigaGuideCmdA(h, (STRPTR)c, NULL); Delay(60); state(c); msgs(h, " ", 2); }
static void list(const char *what)
{
    struct List *l = NULL; struct Node *nd; LONG k = LockAmigaGuideBase(h), r = GetAmigaGuideAttr(AGA_XRefList, h, (ULONG *)&l);
    probe_s(what); probe_s(" list "); probe_dec(r); probe_s(k ? " locked" : " lock 0"); probe_ch('\n');
    if (l) for (nd = l->lh_Head; nd && nd->ln_Succ; nd = nd->ln_Succ)
    {
        struct XRef *x = (struct XRef *)nd;
        probe_s("  type "); probe_dec(nd->ln_Type); probe_s(" pri "); probe_dec(nd->ln_Pri); probe_s(" node "); probe_s(nd->ln_Name ? nd->ln_Name : "NULL"); probe_s(" file "); probe_s((char *)x->xr_File); probe_s(" name "); probe_s((char *)x->xr_Name); probe_s(" line "); probe_dec(x->xr_Line); probe_s(x->xr_DF ? " df set\n" : " df NULL\n");
    }
    UnlockAmigaGuideBase(k);
}
static void load(const char *name) { SetIoErr(0); probe_s("LoadXRef "); probe_s(name); result("", LoadXRef(0, (STRPTR)name)); }

int main(void)
{
    struct NewAmigaGuide n = { 0 }; BPTR l;

    begin(); input_open();
    wr("RAM:a.xref", "XREF:\n\"zebra()\" \"RAM:t.guide\" 4 1\n\"apple\" \"t.guide\" 0 2\n\"Two\" \"RAM:t.guide\" 7 8\nbare t.guide 3\n#\n");
    wr("RAM:b.xref", "XREF:\n\"other\" \"RAM:u.guide\" 1 0\n\"apple\" \"RAM:u.guide\" 1 3\n#\n");
    wr("RAM:c.xref", "no cross references\n");
    wr("RAM:u.guide", "@database u\n@node Main\nu main\n@endnode\n@node other\nu other\n1\n2\n@endnode\n@node apple\nu apple\n@endnode\n");
    n.nag_Name = (STRPTR)"RAM:t.guide"; n.nag_BaseName = (STRPTR)"AGTest";
    h = OpenAmigaGuideAsyncA(&n, NULL); msgs(h, "opened", 60);
    list("at first");
    load("RAM:a.xref"); list("a");
    cmd("LINK zebra()"); cmd("LINK apple"); cmd("LINK two"); cmd("LINK bare"); cmd("LINK other");
    load("RAM:b.xref"); list("a and b"); cmd("LINK other"); cmd("LINK apple");
    load("RAM:b.xref"); load("RAM:c.xref"); load("RAM:none.xref"); load("t.guide");
    l = Lock((STRPTR)"RAM:", ACCESS_READ); SetIoErr(0); result("with a lock", LoadXRef(l, (STRPTR)"a.xref")); SetIoErr(0); result("NULL", LoadXRef(l, NULL)); UnLock(l);
    ExpungeXRef(); list("expunged"); cmd("LINK other");
    P_SECTION("attributes");
    {
        static const ULONG tg[] = { AGA_Path, AGA_Activate, AGA_Context, AGA_HelpGroup, AGA_ARexxPort, AGA_ARexxPortName, AGA_Dummy + 50 }; int i;
        for (i = 0; i < 7; i++) { struct TagItem t[2]; t[0].ti_Tag = tg[i]; t[0].ti_Data = i == 0 ? 0 : 1; t[1].ti_Tag = TAG_DONE; probe_dec(i); result(": set", SetAmigaGuideAttrsA(h, t)); }
    }
    { LONG a = LockAmigaGuideBase(h), b = LockAmigaGuideBase(h); probe_s(a ? "lock set " : "lock 0 "); probe_s(a == b ? "same twice\n" : "differs\n"); UnlockAmigaGuideBase(b); UnlockAmigaGuideBase(a); }
    CloseAmigaGuide(h);
    return 0;
}
