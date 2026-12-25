/*
 * Probe: when the window of a "CON:.../AUTO" file opens.  Fish 970
 * AddressMaster opens CON:0/0/600/70/ARexx-Ausgabe/AUTO as the output of
 * its ARexx programs: 3.1 shows no window before something is written.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase;

static void look(const char *what)
{
    struct Screen *s;
    struct Window *w;
    int found = 0;
    ULONG lock;

    Delay(10);
    lock = LockIBase(0);
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen)
        for (w = s->FirstWindow; w; w = w->NextWindow)
            if (w->Title && w->Title[0] == 'Z' && w->Title[1] == 'q')
                found++;
    UnlockIBase(lock);
    probe_s(what); probe_s(": "); probe_dec(found); probe_s(" window\n");
}

int main(void)
{
    BPTR f;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    if (!IntuitionBase)
        return 20;

    P_SECTION("CON: AUTO");
    f = Open("CON:20/20/300/60/Zq/AUTO", MODE_NEWFILE);
    P_BOOL("opened", f != 0);
    look("after Open");
    P_BOOL("IsInteractive", IsInteractive(f) != 0);
    look("after IsInteractive");
    P_LONG("Write of 0 bytes", Write(f, "", 0));
    look("after Write of 0 bytes");
    P_LONG("Write", Write(f, "hello\n", 6));
    look("after Write");
    P_BOOL("Close", Close(f) != 0);
    look("after Close");

    P_SECTION("AUTO, closed unused");
    f = Open("CON:20/20/300/60/Zq/AUTO/CLOSE", MODE_NEWFILE);
    look("after Open");
    P_BOOL("Close", Close(f) != 0);
    look("after Close");

    P_SECTION("AUTO, WaitForChar");
    f = Open("CON:20/20/300/60/Zq/AUTO", MODE_NEWFILE);
    P_BOOL("WaitForChar", WaitForChar(f, 1000) != 0);
    look("after WaitForChar");
    Close(f);

    P_SECTION("AUTO, SetMode");
    f = Open("CON:20/20/300/60/Zq/AUTO", MODE_NEWFILE);
    P_BOOL("SetMode", SetMode(f, 1) != 0);
    look("after SetMode");
    Close(f);

    P_SECTION("RAW: AUTO");
    f = Open("RAW:20/20/300/60/Zq/AUTO", MODE_NEWFILE);
    look("after Open");
    P_LONG("Write", Write(f, "x", 1));
    look("after Write");
    Close(f);
    look("after Close");
    CloseLibrary((struct Library *)IntuitionBase);
    return 0;
}
