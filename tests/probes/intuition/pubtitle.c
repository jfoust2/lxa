/*
 * Probe: Screen->Title and DefaultTitle of a screen opened with SA_PubName
 * and no title, NULL title, with one, and of a private screen (Fish 599 MoG).
 */
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct Library *IntuitionBase;

static void one(const char *what, ULONG t1, ULONG d1, ULONG t2, ULONG d2, UBYTE *nstitle, BOOL ns)
{
    struct NewScreen n = { 0, 0, 640, 200, 1, 0, 1, 0x8000, CUSTOMSCREEN, NULL, nstitle, NULL, NULL };
    struct Screen *s = OpenScreenTags(ns ? &n : NULL, SA_Depth, 1, SA_DisplayID, 0x8000, t1, d1, t2, d2, TAG_DONE);

    probe_s(what); probe_s(": ");
    if (!s) {
        probe_s("no screen\n");
        return;
    }
    probe_s(s->Title ? (char *)s->Title : "NULL"); probe_s(" / ");
    probe_s(s->DefaultTitle ? (char *)s->DefaultTitle : "NULL"); probe_ch('\n');
    CloseScreen(s);
}

int main(void)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    one("nothing", TAG_IGNORE, 0, TAG_IGNORE, 0, NULL, FALSE);
    one("PubName", SA_PubName, (ULONG)"LXAPUB", TAG_IGNORE, 0, NULL, FALSE);
    one("PubName, Title NULL", SA_PubName, (ULONG)"LXAPUB", SA_Title, 0, NULL, FALSE);
    one("PubName, Title", SA_PubName, (ULONG)"LXAPUB", SA_Title, (ULONG)"Title", NULL, FALSE);
    one("Title, PubName", SA_Title, (ULONG)"Title", SA_PubName, (ULONG)"LXAPUB", NULL, FALSE);
    one("NewScreen, PubName", SA_PubName, (ULONG)"LXAPUB", TAG_IGNORE, 0, NULL, TRUE);
    one("NewScreen with a title, PubName", SA_PubName, (ULONG)"LXAPUB", TAG_IGNORE, 0, (UBYTE *)"NS", TRUE);
    one("PubName, Title empty", SA_PubName, (ULONG)"LXAPUB", SA_Title, (ULONG)"", NULL, FALSE);
    probe_flush();
    return 0;
}
