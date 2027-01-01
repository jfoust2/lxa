/*
 * Probe (Phase 254): the guide window's ARexx port and the ARexx functions
 * of amigaguide.library.
 * rdd: time 150
 */
#define AG_INPUT
#include "ag.h"
#include <rexx/storage.h>
#include <rexx/rxslib.h>
#include <clib/rexxsyslib_protos.h>
#include <inline/rexxsyslib.h>

struct Library *RexxSysBase = NULL;
static APTR h;
static struct MsgPort *reply;

static void rx(const char *port, const char *c)
{
    struct RexxMsg *m = CreateRexxMsg(reply, NULL, NULL); struct MsgPort *p; int i;
    m->rm_Args[0] = (STRPTR)CreateArgstring((STRPTR)c, ({ int n = 0; while (c[n]) n++; n; })); m->rm_Action = RXCOMM | RXFF_RESULT;
    probe_s("  \""); probe_s(c); probe_s("\" ");
    Forbid(); if ((p = FindPort((STRPTR)port))) PutMsg(p, (struct Message *)m); Permit();
    if (!p) { probe_s("no port\n"); return; }
    for (i = 0; i < 100 && !GetMsg(reply); i++) Delay(2);
    if (i == 100) { probe_s("no reply\n"); return; }
    probe_s("rc "); probe_dec(m->rm_Result1); probe_ch(' '); if (!m->rm_Result1 && m->rm_Result2) { probe_ch('"'); probe_s((char *)m->rm_Result2); probe_ch('"'); } else probe_dec(m->rm_Result2); probe_ch('\n');
    Delay(40);
}
static void fn(int n, const char *a, const char *b, const char *c, const char *d, const char *e, const char *f)
{
    struct RexxMsg *m = CreateRexxMsg(reply, NULL, NULL); const char *v[6] = { a, b, c, d, e, f }; static ULONG r[2]; int i;
    probe_s(" ");
    for (i = 0; i <= n; i++) { int k = 0; probe_ch(' '); probe_s(v[i] ? v[i] : "-"); if (v[i]) { while (v[i][k]) k++; m->rm_Args[i] = (STRPTR)CreateArgstring((STRPTR)v[i], k); } }
    m->rm_Action = RXFUNC | RXFF_RESULT | n;
    { register struct RexxMsg *a0 __asm("a0") = m; register APTR a6 __asm("a6") = AmigaGuideBase; register ULONG d0 __asm("d0"); register ULONG a1 __asm("a1") = (ULONG)r;
      __asm volatile ("move.l a1,-(sp)\n\tjsr a6@(-30:W)\n\tmove.l (sp)+,a1\n\tmovem.l d0/a0,(a1)" : "=r"(d0), "+r"(a0), "+r"(a1) : "r"(a6) : "d1", "memory", "cc"); }
    probe_s(" -> "); probe_dec(r[0]); probe_ch(' '); if (!r[0] && r[1]) { probe_ch('"'); probe_s((char *)r[1]); probe_ch('"'); } else probe_s(r[1] ? "set" : "0"); probe_ch('\n');
    Delay(60); if (guide_window()) { state("    window"); key(0x45, 0); Delay(20); }
}

int main(void)
{
    struct NewAmigaGuide n = { 0 }; struct Node *p; static char name[40]; int k = 0;

    begin(); input_open(); RexxSysBase = OpenLibrary((STRPTR)"rexxsyslib.library", 36);
    if (!RexxSysBase) { probe_s("no rexxsyslib\n"); return 0; }
    reply = CreateMsgPort(); wr("RAM:a.xref", "XREF:\n\"zebra\" \"RAM:t.guide\" 4 1\n\"two\" \"RAM:t.guide\" 0 2\n#\n");
    n.nag_Name = (STRPTR)"RAM:t.guide"; n.nag_BaseName = (STRPTR)"AGTest"; n.nag_ClientPort = (STRPTR)"AGTEST";
    h = OpenAmigaGuideAsyncA(&n, NULL); Delay(50); SendAmigaGuideCmdA(h, (STRPTR)"LINK long", NULL); Delay(60);
    Forbid(); for (p = SysBase->PortList.lh_Head; p->ln_Succ; p = p->ln_Succ) if (p->ln_Name && p->ln_Name[0] == 'A' && p->ln_Name[1] == 'G') { k = 0; while (p->ln_Name[k]) { name[k] = p->ln_Name[k]; k++; } name[k] = 0; } Permit();
    probe_s("port "); probe_s(name); probe_ch('\n');
    {
        static const char *c[] = { "LINK two", "link nowhere", "ALINK long 5", "WINDOWTOBACK", "WINDOWTOFRONT", "ACTIVATEWINDOW", "ZOOMWINDOW", "UNZOOMWINDOW", "MOVEWINDOW 0 20", "SIZEWINDOW 400 100", "CHANGEWINDOWBOX 10 20 300 120", "GETCURRENTDIR", "GETDOCUMENT", "GETCURRENTNODE", "PREVIOUS", "next", "BROWSE NEXT", "RETRACE", "COPY", "nonsense", "", "BEEP", "SCROLL DOWN", "CLOSE", "QUIT" }; int i;
        for (i = 0; i < 25; i++) { rx(name, c[i]); state("   "); }
    }
    CloseAmigaGuide(h); Delay(20);
    P_SECTION("functions");
    fn(1, "LOADXREF", "RAM:a.xref", 0, 0, 0, 0); fn(1, "LoadXRef", "RAM:a.xref", 0, 0, 0, 0); fn(1, "LOADXREF", "RAM:none", 0, 0, 0, 0); fn(0, "LOADXREF", 0, 0, 0, 0, 0);
    fn(1, "GETXREF", "zebra", 0, 0, 0, 0); fn(1, "GETXREF", "ZEBRA", 0, 0, 0, 0); fn(1, "GETXREF", "nothing", 0, 0, 0, 0); fn(0, "GETXREF", 0, 0, 0, 0, 0);
    fn(0, "NONSENSE", 0, 0, 0, 0, 0);
    fn(2, "SHOWNODE", 0, "RAM:t.guide", 0, 0, 0); fn(3, "SHOWNODE", 0, "RAM:t.guide", "two", 0, 0); fn(4, "SHOWNODE", 0, "RAM:t.guide", "long", "7", 0); fn(5, "SHOWNODE", 0, 0, 0, 0, "zebra"); fn(3, "SHOWNODE", "Workbench", "RAM:none.guide", "two", 0, 0); fn(0, "SHOWNODE", 0, 0, 0, 0, 0);
    fn(5, "SHOWNODE", "Workbench", "RAM:none.guide", "two", "0", "");      /* with a guide that exists it waits for the user */
    return 0;
}
