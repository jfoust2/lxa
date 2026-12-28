/*
 * Probe: "*" and CONSOLE: are the console of the process, also when it is a
 * CON: window set with SetConsoleTask() or given as input to a child; and
 * the window stays until the last handle on it is closed.  Fish 747 AUSH
 * starts its shell this way.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <intuition/intuitionbase.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase;

static int window(void)
{
    struct Screen *s = LockPubScreen(NULL);
    struct Window *w;
    int n = 0;

    for (w = s->FirstWindow; w; w = w->NextWindow)
        if (w->Title && !strcmp((char *)w->Title, "constar"))
            n++;
    UnlockPubScreen(NULL, s);
    return n;
}

static void handle(const char *what, BPTR f, struct MsgPort *port)
{
    probe_s(what); probe_s(": ");
    if (!f) {
        probe_s("not opened\n");
        return;
    }
    probe_s(((struct FileHandle *)BADDR(f))->fh_Type == port ? "the window" : "elsewhere");
    probe_s(IsInteractive(f) ? ", interactive" : ", not interactive");
    probe_s(", write "); probe_dec(Write(f, "text\n", 5));
    probe_s(", char waiting "); probe_dec(WaitForChar(f, 1000)); probe_ch('\n');
}

int main(int argc, char **argv)
{
    struct MsgPort *old, *port;
    BPTR con, a, b, c;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    con = Open("CON:0/20/300/100/constar", MODE_OLDFILE);
    if (!con)
        return 20;
    port = ((struct FileHandle *)BADDR(con))->fh_Type;
    old = SetConsoleTask(port);
    a = Open("*", MODE_NEWFILE);
    b = Open("CONSOLE:", MODE_OLDFILE);
    c = Open("console:", MODE_READWRITE);
    handle("*", a, port);
    handle("CONSOLE:", b, port);
    handle("console:", c, port);
    probe_s("windows "); probe_dec(window()); probe_ch('\n');
    if (a) Close(a);
    probe_s("* closed "); probe_dec(window()); probe_ch('\n');
    Close(con);
    Delay(5);
    probe_s("CON: closed "); probe_dec(window()); probe_ch('\n');
    handle("CONSOLE: again", b, port);
    if (b) Close(b);
    if (c) Close(c);
    Delay(5);
    probe_s("all closed "); probe_dec(window()); probe_ch('\n');
    SetConsoleTask(old);
    a = Open("*", MODE_OLDFILE);
    probe_s("* afterwards "); probe_s(!a ? "none" : ((struct FileHandle *)BADDR(a))->fh_Type == port ? "the window" : "the old console"); probe_ch('\n');
    if (a) Close(a);
    probe_flush();
    return 0;
}
