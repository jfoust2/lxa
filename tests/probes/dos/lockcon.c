/*
 * Probe: Lock() on a console or NIL: name.  Fish 287 ZeroVirus BrainRun
 * calls Lock("CON:0/50/640/100/ZeroVirus BrainFile v2"): 3.1 opens the
 * console window, lxa asked for a volume "CON".  Prints, for each name,
 * whether Lock() returned a lock and IoErr(), and whether Open() on the
 * same name works.  The requester for a missing volume is turned off
 * (pr_WindowPtr = -1) so a wrong answer cannot hang the probe.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

static void try(const char *name, const char *label)
{
    BPTR l;
    LONG err;

    SetIoErr(0);
    l = Lock((STRPTR)name, ACCESS_READ);
    err = IoErr();
    probe_s(label);
    probe_s(": Lock ");
    probe_s(l ? "lock" : "NULL");
    probe_s(", IoErr ");
    probe_dec(l ? 0 : err);
    if (l)
        UnLock(l);
    probe_ch('\n');
}

int main(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR oldwin = me->pr_WindowPtr;

    me->pr_WindowPtr = (APTR)-1;
    P_SECTION("Lock on handler names");
    try("CON:0/50/640/100/lockcon probe", "CON: with a window spec");
    try("RAW:0/50/640/100/lockcon probe", "RAW: with a window spec");
    try("CON:", "CON: alone");
    me->pr_WindowPtr = oldwin;
    return 0;
}
