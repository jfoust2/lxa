/*
 * Probe: the title of system requesters: AutoRequest's BuildSysRequest()
 * and BuildEasyRequestArgs() with and without a reference window, whose
 * title is NULL, empty or a text (Fish 35 TriClops: AutoRequest() for an
 * untitled window is called "System Request").
 */
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct Library *IntuitionBase;

static struct IntuiText body = { 0, 1, JAM1, 8, 8, NULL, (UBYTE *)"Body", NULL };
static struct IntuiText yes = { 0, 1, JAM1, 6, 3, NULL, (UBYTE *)"Yes", NULL };
static struct IntuiText no = { 0, 1, JAM1, 6, 3, NULL, (UBYTE *)"No", NULL };

static void show(const char *what, struct Window *r)
{
    probe_s("  "); probe_s(what); probe_s(": ");
    if (!r || r == (struct Window *)1) {
        probe_dec((LONG)r); probe_ch('\n');
        return;
    }
    if (r->Title) {
        probe_ch('['); probe_s((char *)r->Title); probe_ch(']');
    } else
        probe_s("NULL");
    probe_ch(' '); probe_dec(r->Width); probe_ch(' '); probe_dec(r->Height); probe_ch('\n');
    FreeSysRequest(r);
}

static void run(const char *name, struct Window *w)
{
    struct EasyStruct es = { sizeof(es), 0, NULL, (UBYTE *)"Body", (UBYTE *)"Yes|No" };

    P_SECTION(name);
    show("BuildSysRequest", BuildSysRequest(w, &body, &yes, &no, 0, 200, 60));
    show("EasyRequest, title NULL", BuildEasyRequestArgs(w, &es, 0, NULL));
    es.es_Title = (UBYTE *)"";
    show("EasyRequest, title empty", BuildEasyRequestArgs(w, &es, 0, NULL));
    es.es_Title = (UBYTE *)"Mine";
    show("EasyRequest, title Mine", BuildEasyRequestArgs(w, &es, 0, NULL));
    if (w)
        CloseWindow(w);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    if (!IntuitionBase)
        return 20;
    run("no window", NULL);
    run("window without a title", OpenWindowTags(NULL, WA_Width, 200, WA_Height, 60, TAG_DONE));
    run("window with an empty title", OpenWindowTags(NULL, WA_Width, 200, WA_Height, 60, WA_Title, (ULONG)"", TAG_DONE));
    run("window with a title", OpenWindowTags(NULL, WA_Width, 200, WA_Height, 60, WA_Title, (ULONG)"Program", TAG_DONE));
    probe_flush();
    return 0;
}
