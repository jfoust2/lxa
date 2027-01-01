/*
 * Probe (Phase 254): what OpenAmigaGuideA() and OpenAmigaGuideAsyncA() make
 * of the fields of NewAmigaGuide, and how they fail.
 * rdd: time 120
 */
#define AG_INPUT
#include "ag.h"

static STRPTR context[] = { (STRPTR)"Main", (STRPTR)"two", (STRPTR)"long", NULL };

static void async(const char *what, struct NewAmigaGuide *n, struct TagItem *t, const char *c)
{
    APTR h;
    probe_s(what); SetIoErr(0);
    h = OpenAmigaGuideAsyncA(n, t);
    probe_s(h ? " handle" : " NULL"); probe_s(", IoErr "); probe_dec(IoErr()); probe_ch('\n');
    if (!h) return;
    msgs(h, " opened", 40); state(" opened");
    if (c) { probe_s(" send "); probe_dec(SendAmigaGuideCmdA(h, (STRPTR)c, NULL)); probe_ch('\n'); msgs(h, " then", 60); state(" window"); { struct Window *w = guide_window(); if (w) { probe_s(w == IntuitionBase->ActiveWindow ? " active" : " not active"); probe_s(w->WScreen->Title && w->WScreen->Title[0] == 'M' ? " on my screen\n" : " on the Workbench\n"); } } }
    CloseAmigaGuide(h);
}

/* ends the guide that keeps the other process waiting */
int main(void)
{
    struct NewAmigaGuide z = { 0 }, n;
    struct TagItem st[] = { { SA_Title, (ULONG)"My screen" }, { SA_Depth, 2 }, { SA_PubName, (ULONG)"MYPUB" }, { TAG_DONE } };
    struct Screen *s;
    APTR h;

    begin(); input_open();
    z.nag_Name = (STRPTR)"RAM:t.guide"; z.nag_BaseName = (STRPTR)"AGTest";
    n = z; n.nag_Name = (STRPTR)"RAM:none.guide"; async("no file", &n, NULL, "LINK Main");
    n = z; n.nag_Name = NULL; async("no name", &n, NULL, "LINK RAM:t.guide/two");
    n = z; n.nag_Lock = Lock((STRPTR)"RAM:", ACCESS_READ); n.nag_Name = (STRPTR)"t.guide"; async("lock", &n, NULL, "LINK two");
    P_LONG("lock still good", NameFromLock(n.nag_Lock, (STRPTR)probe_buf + 128, 100) != 0); UnLock(n.nag_Lock);
    n = z; n.nag_Flags = HTF_NOACTIVATE; async("no activate", &n, NULL, "LINK two");
    n = z; n.nag_Flags = HTF_LOAD_INDEX; async("load index", &n, NULL, "LINK two");
    s = OpenScreenTagList(NULL, st); PubScreenStatus(s, 0);
    n = z; n.nag_Screen = s; async("screen", &n, NULL, "LINK two");
    n = z; n.nag_PubScreen = (STRPTR)"MYPUB"; async("public screen", &n, NULL, "LINK two");
    n = z; n.nag_PubScreen = (STRPTR)"NOPUB"; async("missing public screen", &n, NULL, "LINK two");
    CloseScreen(s);
    n = z; n.nag_Context = context; n.nag_Extens = NULL;
    { struct TagItem t[] = { { AGA_Context, 2 }, { AGA_Activate, TRUE }, { TAG_DONE } }; async("context tags", &n, t, NULL); }
    P_SECTION("OpenAmigaGuide");
    n = z; n.nag_Name = (STRPTR)"RAM:none.guide"; SetIoErr(0); h = OpenAmigaGuideA(&n, NULL); probe_s(h ? "handle" : "NULL"); probe_s(", IoErr "); probe_dec(IoErr()); probe_ch('\n'); if (h) CloseAmigaGuide(h);
    n = z; n.nag_Node = (STRPTR)"nowhere"; SetIoErr(0); h = OpenAmigaGuideA(&n, NULL); probe_s(h ? "handle" : "NULL"); probe_s(", IoErr "); probe_dec(IoErr()); probe_ch('\n'); if (h) CloseAmigaGuide(h);
    return 0;
}
