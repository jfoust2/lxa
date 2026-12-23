/*
 * Probe: an assign re-pointed in the DosList itself.  1.x programs walk
 * rn_Info->di_DevInfo under Forbid() and write their own lock into an
 * assign's dol_Lock (Project D's Supervisor does it with LIBS: to load
 * Project_D.library from ":libs", and writes the old lock back).  Names
 * with that assign must follow the new lock at once.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <string.h>
#include "probe.h"

extern struct DosLibrary *DOSBase;

static struct DosList *find(const char *name)
{
    struct DosInfo *info = (struct DosInfo *)BADDR(DOSBase->dl_Root->rn_Info);
    struct DosList *dl;
    LONG n = strlen(name);

    for (dl = (struct DosList *)BADDR(info->di_DevInfo); dl; dl = (struct DosList *)BADDR(dl->dol_Next))
    {
        UBYTE *b = (UBYTE *)BADDR(dl->dol_Name);
        if (dl->dol_Type == DLT_DIRECTORY && b && b[0] == n && !memcmp(b + 1, name, n))
            return dl;
    }
    return NULL;
}

static void put(const char *path)
{
    BPTR fh = Open((STRPTR)path, MODE_NEWFILE);
    if (fh)
        Close(fh);
}

static void try(const char *what, const char *path)
{
    BPTR l = Lock((STRPTR)path, ACCESS_READ);
    P_NULL(what, l);
    if (l)
        UnLock(l);
}

static void mk(const char *d)
{
    BPTR l = CreateDir((STRPTR)d);
    if (l)
        UnLock(l);
}

int main(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR oldwin = me->pr_WindowPtr;
    struct DosList *dl;
    BPTR l, mine, old = 0;
    struct MsgPort *oldtask = NULL;

    me->pr_WindowPtr = (APTR)-1;
    mk("RAM:ap1"); mk("RAM:ap2");
    put("RAM:ap1/one"); put("RAM:ap2/two");
    l = Lock((STRPTR)"RAM:ap1", ACCESS_READ);
    if (!AssignLock((STRPTR)"APPROBE", l))
        UnLock(l);

    P_SECTION("an assign whose dol_Lock the program replaces");
    try("APPROBE:one", "APPROBE:one");
    try("APPROBE:two", "APPROBE:two");

    mine = Lock((STRPTR)"RAM:ap2", ACCESS_READ);
    Forbid();
    dl = find("APPROBE");
    if (dl)
    {
        old = dl->dol_Lock;
        oldtask = dl->dol_Task;
        dl->dol_Lock = mine;
        dl->dol_Task = ((struct FileLock *)BADDR(mine))->fl_Task;
    }
    Permit();
    P_NULL("entry found", dl);
    try("patched: APPROBE:one", "APPROBE:one");
    try("patched: APPROBE:two", "APPROBE:two");
    {
        BPTR fh = Open((STRPTR)"APPROBE:two", MODE_OLDFILE);
        P_NULL("patched: Open APPROBE:two", fh);
        if (fh)
            Close(fh);
    }

    Forbid();
    dl = find("APPROBE");
    if (dl)
    {
        dl->dol_Lock = old;
        dl->dol_Task = oldtask;
    }
    Permit();
    try("restored: APPROBE:one", "APPROBE:one");
    try("restored: APPROBE:two", "APPROBE:two");
    UnLock(mine);

    AssignLock((STRPTR)"APPROBE", 0);
    DeleteFile((STRPTR)"RAM:ap1/one"); DeleteFile((STRPTR)"RAM:ap2/two");
    DeleteFile((STRPTR)"RAM:ap1"); DeleteFile((STRPTR)"RAM:ap2");
    me->pr_WindowPtr = oldwin;
    probe_flush();
    return 0;
}
