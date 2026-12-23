/*
 * Probe: PROGDIR: follows the process's pr_HomeDir.  DynaCADD 2.00 started
 * from a script (Run DynaCADD/DynaCADD) locks "PROGDIR:Config/DynaCADD.ALT":
 * lxa looked in the directory of the program lxa itself was started with
 * (SYS:C, where Execute lives).  The probe points pr_HomeDir at a drawer it
 * made in RAM: and prints what PROGDIR: names then.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

static void try(const char *name)
{
    BPTR l;
    LONG err;
    static char buf[128];

    SetIoErr(0);
    l = Lock((STRPTR)name, ACCESS_READ);
    err = IoErr();
    probe_s(name);
    probe_s(": ");
    if (l)
    {
        if (NameFromLock(l, (STRPTR)buf, sizeof(buf)))
            probe_s(buf);
        else
            probe_s("lock without a name");
        UnLock(l);
    }
    else
    {
        probe_s("NULL, IoErr ");
        probe_dec(err);
    }
    probe_ch('\n');
}

int main(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR oldwin = me->pr_WindowPtr;
    BPTR oldhome = me->pr_HomeDir;
    BPTR dir, fh;

    me->pr_WindowPtr = (APTR)-1;
    dir = CreateDir((STRPTR)"RAM:progdir_probe");
    if (dir)
        UnLock(dir);
    dir = CreateDir((STRPTR)"RAM:progdir_probe/Config");
    if (dir)
        UnLock(dir);
    fh = Open((STRPTR)"RAM:progdir_probe/Config/file", MODE_NEWFILE);
    if (fh)
        Close(fh);

    P_SECTION("PROGDIR: with pr_HomeDir on RAM:progdir_probe");
    dir = Lock((STRPTR)"RAM:progdir_probe", ACCESS_READ);
    me->pr_HomeDir = dir;
    try("PROGDIR:");
    try("PROGDIR:Config");
    try("PROGDIR:Config/file");
    try("progdir:config/FILE");
    try("PROGDIR:missing");
    fh = Open((STRPTR)"PROGDIR:Config/file", MODE_OLDFILE);
    probe_s("Open PROGDIR:Config/file: ");
    probe_s(fh ? "ok" : "NULL");
    probe_ch('\n');
    if (fh)
        Close(fh);
    me->pr_HomeDir = oldhome;
    if (dir)
        UnLock(dir);

    DeleteFile((STRPTR)"RAM:progdir_probe/Config/file");
    DeleteFile((STRPTR)"RAM:progdir_probe/Config");
    DeleteFile((STRPTR)"RAM:progdir_probe");
    me->pr_WindowPtr = oldwin;
    return 0;
}
