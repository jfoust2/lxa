/*
 * Probe: which IDCMP messages does ActivateGadget() of a string gadget
 * send?  Fish 574 NewZAP 3.3 activates its "Filespec" string gadget
 * (GACT_IMMEDIATE | GACT_RELVERIFY) and then sits in WaitPort() on the
 * window port before it draws the rest of its window.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct Library *IntuitionBase;

static UBYTE buf[40], undo[40];

static void drain(struct Window *w, const char *label)
{
    struct IntuiMessage *m;
    int n = 0;

    probe_s(label);
    probe_s(":");
    while ((m = (struct IntuiMessage *)GetMsg(w->UserPort))) {
        probe_s(" ");
        if (m->Class == IDCMP_GADGETDOWN) probe_s("GADGETDOWN");
        else if (m->Class == IDCMP_GADGETUP) probe_s("GADGETUP");
        else if (m->Class == IDCMP_ACTIVEWINDOW) probe_s("ACTIVEWINDOW");
        else if (m->Class == IDCMP_INACTIVEWINDOW) probe_s("INACTIVEWINDOW");
        else { probe_s("class "); probe_hex(m->Class, 8); }
        if (m->Class == IDCMP_GADGETDOWN || m->Class == IDCMP_GADGETUP) {
            probe_s(" id ");
            probe_dec(((struct Gadget *)m->IAddress)->GadgetID);
            probe_s(" code ");
            probe_dec(m->Code);
        }
        ReplyMsg((struct Message *)m);
        n++;
    }
    if (!n)
        probe_s(" none");
    probe_ch('\n');
}

static void one(const char *label, UWORD activation, ULONG idcmp)
{
    static struct StringInfo si;
    static struct Gadget g, g2;
    static struct StringInfo si2;
    static UBYTE buf2[40], undo2[40];
    struct Window *w;
    WORD i;
    UBYTE *p;

    for (p = (UBYTE *)&si, i = 0; i < (WORD)sizeof(si); i++) p[i] = 0;
    for (p = (UBYTE *)&g, i = 0; i < (WORD)sizeof(g); i++) p[i] = 0;
    for (p = (UBYTE *)&si2, i = 0; i < (WORD)sizeof(si2); i++) p[i] = 0;
    for (p = (UBYTE *)&g2, i = 0; i < (WORD)sizeof(g2); i++) p[i] = 0;
    buf[0] = 0; buf2[0] = 0;
    si.Buffer = buf; si.UndoBuffer = undo; si.MaxChars = 39;
    si2.Buffer = buf2; si2.UndoBuffer = undo2; si2.MaxChars = 39;
    g.NextGadget = &g2;
    g.LeftEdge = 20; g.TopEdge = 20; g.Width = 200; g.Height = 8;
    g.Flags = GFLG_GADGHCOMP; g.Activation = activation;
    g.GadgetType = GTYP_STRGADGET; g.SpecialInfo = (APTR)&si; g.GadgetID = 7;
    g2.LeftEdge = 20; g2.TopEdge = 36; g2.Width = 200; g2.Height = 8;
    g2.Flags = GFLG_GADGHCOMP; g2.Activation = activation;
    g2.GadgetType = GTYP_STRGADGET; g2.SpecialInfo = (APTR)&si2; g2.GadgetID = 8;

    w = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 300, WA_Height, 70,
                       WA_Title, (ULONG)"actgadmsg", WA_DragBar, TRUE, WA_Activate, TRUE,
                       WA_Gadgets, (ULONG)&g, WA_IDCMP, idcmp, TAG_END);
    if (!w) {
        probe_s("no window\n");
        return;
    }
    P_SECTION(label);
    Delay(25);
    drain(w, "after open");
    P_BOOL("ActivateGadget first", ActivateGadget(&g, w, NULL));
    Delay(25);
    drain(w, "after it");
    P_BOOL("first selected", (g.Flags & GFLG_SELECTED) != 0);
    P_BOOL("ActivateGadget second", ActivateGadget(&g2, w, NULL));
    Delay(25);
    drain(w, "after it");
    P_BOOL("first selected", (g.Flags & GFLG_SELECTED) != 0);
    P_BOOL("second selected", (g2.Flags & GFLG_SELECTED) != 0);
    P_BOOL("ActivateGadget second again", ActivateGadget(&g2, w, NULL));
    Delay(25);
    drain(w, "after it");
    P_BOOL("ActivateGadget first again", ActivateGadget(&g, w, NULL));
    Delay(25);
    drain(w, "after it");
    CloseWindow(w);
    Delay(10);
}

int main(void)
{
    ULONG all = IDCMP_GADGETDOWN | IDCMP_GADGETUP | IDCMP_ACTIVEWINDOW | IDCMP_INACTIVEWINDOW;

    IntuitionBase = OpenLibrary("intuition.library", 37);
    if (!IntuitionBase)
        return 20;
    one("IMMEDIATE | RELVERIFY", GACT_IMMEDIATE | GACT_RELVERIFY, all);
    one("RELVERIFY", GACT_RELVERIFY, all);
    one("IMMEDIATE", GACT_IMMEDIATE, all);
    one("no activation flags", 0, all);
    one("IMMEDIATE | RELVERIFY, no IDCMP_GADGETDOWN", GACT_IMMEDIATE | GACT_RELVERIFY,
        IDCMP_GADGETUP | IDCMP_ACTIVEWINDOW);
    CloseLibrary(IntuitionBase);
    probe_flush();
    return 0;
}
