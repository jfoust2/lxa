/*
 * Probe (Phase 254): amigaguide.library from a program's side - a guide
 * opened in the background: messages, contexts, commands, attributes.
 * rdd: time 120
 */
#include "ag.h"

static APTR h;
static STRPTR context[] = { (STRPTR)"Main", (STRPTR)"two", (STRPTR)"long", (STRPTR)"nowhere", NULL };

static void cmd(const char *c, int ticks)
{
    probe_s("command \""); probe_s(c); probe_s("\" "); SetIoErr(0); result("", SendAmigaGuideCmdA(h, (STRPTR)c, NULL)); msgs(h, " then", ticks); title();
}
static void attr(const char *n, ULONG tag)
{
    ULONG v = 0x12345678; LONG r;
    r = GetAmigaGuideAttr(tag, h, &v);
    probe_s("  attribute "); probe_s(n); probe_s(" returns "); probe_dec(r); probe_s(v == 0x12345678 ? " untouched" : v == 0 ? " 0" : v < 1000 ? " small" : " set"); probe_ch('\n');
}

int main(void)
{
    struct NewAmigaGuide n = { 0 };
    int i;

    begin();
    probe_s("strings:\n"); probe_flush();
    for (i = 100; i < 114; i++) { STRPTR s = GetAmigaGuideString(i); if (s && *s) { probe_ch(' '); probe_dec(i); probe_ch(' '); probe_s((char *)s); probe_ch('\n'); } }
    n.nag_Name = (STRPTR)"RAM:t.guide"; n.nag_BaseName = (STRPTR)"AGTest"; n.nag_ClientPort = (STRPTR)"AGTEST"; n.nag_Context = context;
    SetIoErr(0);
    probe_s("open\n"); probe_flush(); h = OpenAmigaGuideAsyncA(&n, NULL);
    P_LONG("handle", h != NULL); if (!h) { P_LONG("IoErr", IoErr()); return 0; }
    P_LONG("one signal", AmigaGuideSignal(h) && !(AmigaGuideSignal(h) & (AmigaGuideSignal(h) - 1)));
    msgs(h, "opened", 100);
    windows("opened");
    P_LONG("port", FindPort((STRPTR)"AGTEST") != NULL);
    attr("Path", AGA_Path); attr("XRefList", AGA_XRefList); attr("Activate", AGA_Activate); attr("Context", AGA_Context); attr("HelpGroup", AGA_HelpGroup); attr("ARexxPort", AGA_ARexxPort); attr("ARexxPortName", AGA_ARexxPortName); attr("unknown", AGA_Dummy + 40);
    P_SECTION("context");
    for (i = 0; i < 6; i++) { probe_dec(i); result(": SetAmigaGuideContext", SetAmigaGuideContextA(h, i, NULL)); }
    SetAmigaGuideContextA(h, 1, NULL);
    SetIoErr(0); result("SendAmigaGuideContext", SendAmigaGuideContextA(h, NULL));
    msgs(h, " then", 150); windows("context 1");
    attr("Context", AGA_Context); attr("ARexxPort", AGA_ARexxPort);
    SetAmigaGuideContextA(h, 2, NULL); result("SendAmigaGuideContext", SendAmigaGuideContextA(h, NULL)); msgs(h, " then", 60); title();
    { struct TagItem c[] = { { AGA_Context, 1 }, { TAG_DONE } }; result("SendAmigaGuideCmd with AGA_Context", SendAmigaGuideCmdA(h, NULL, c)); msgs(h, " then", 60); title(); c[0].ti_Data = 9; result("one that is not there", SendAmigaGuideCmdA(h, NULL, c)); msgs(h, " then", 30); result("nothing at all", SendAmigaGuideCmdA(h, NULL, NULL)); msgs(h, " then", 30); }
    SetAmigaGuideContextA(h, 3, NULL); result("SendAmigaGuideContext", SendAmigaGuideContextA(h, NULL)); msgs(h, " then", 60); title();
    P_SECTION("commands");
    cmd("LINK two", 60); cmd("link RAM:t.guide/Main", 60); cmd("LINK nowhere", 60); cmd("nonsense", 40); cmd("", 30); cmd("BEEP", 30);
    cmd("CLOSE", 60); windows("closed");
    cmd("LINK long 5", 100);
    cmd("QUIT", 60); windows("quit");
    cmd("LINK two", 60);
    CloseAmigaGuide(h);
    Delay(20); windows("after CloseAmigaGuide"); P_LONG("port", FindPort((STRPTR)"AGTEST") != NULL);
    CloseLibrary(AmigaGuideBase);
    return 0;
}
