/*
 * Probe: an assign linked into the DosList by hand.  The 1.x BCPL C:Assign
 * builds the entry itself, puts it at the head of rn_Info->di_DevInfo and
 * removes it the same way; names must follow at once.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include <string.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static struct DosInfo *info(void)
{
    return (struct DosInfo *)BADDR(DOSBase->dl_Root->rn_Info);
}

static LONG entries(const char *name)
{
    struct DosList *dl;
    LONG n = strlen(name), found = 0;

    Forbid();
    for (dl = (struct DosList *)BADDR(info()->di_DevInfo); dl; dl = (struct DosList *)BADDR(dl->dol_Next))
    {
        UBYTE *b = (UBYTE *)BADDR(dl->dol_Name);
        if (dl->dol_Type == DLT_DIRECTORY && b && b[0] == n && !memcmp(b + 1, name, n))
            found++;
    }
    Permit();
    return found;
}

static void look(const char *what)
{
    BPTR l;
    LONG err;

    P_SECTION(what);
    P_LONG("entries", entries("ZQL"));
    l = Lock((STRPTR)"ZQL:afile", SHARED_LOCK);
    err = l ? 0 : IoErr();
    P_LONG("Lock", l != 0);
    P_LONG("IoErr", err);
    if (l)
        UnLock(l);
    P_LONG("entries", entries("ZQL"));
}

/* take the entry out of the list; its memory stays */
static LONG unlink_entry(const char *name)
{
    BPTR *link = &info()->di_DevInfo;
    LONG n = strlen(name), r = 0;

    Forbid();
    while (*link)
    {
        struct DosList *dl = (struct DosList *)BADDR(*link);
        UBYTE *b = (UBYTE *)BADDR(dl->dol_Name);
        if (dl->dol_Type == DLT_DIRECTORY && b && b[0] == n && !memcmp(b + 1, name, n))
        {
            *link = dl->dol_Next;
            r++;
            break;
        }
        link = &dl->dol_Next;
    }
    Permit();
    return r;
}

static struct DosList *link_entry(const char *name, const char *dir, BOOL tail)
{
    struct DosList *dl = AllocVec(sizeof(*dl), MEMF_PUBLIC | MEMF_CLEAR);
    UBYTE *b = AllocVec(40, MEMF_PUBLIC | MEMF_CLEAR);
    BPTR l = Lock((STRPTR)dir, SHARED_LOCK), *link;

    if (!dl || !b || !l)
        return NULL;
    b[0] = strlen(name);
    memcpy(b + 1, name, b[0]);
    dl->dol_Type = DLT_DIRECTORY;
    dl->dol_Name = MKBADDR(b);
    dl->dol_Lock = l;
    dl->dol_Task = ((struct FileLock *)BADDR(l))->fl_Task;
    Forbid();
    link = &info()->di_DevInfo;
    while (tail && *link)
        link = &((struct DosList *)BADDR(*link))->dol_Next;
    dl->dol_Next = *link;
    *link = MKBADDR(dl);
    Permit();
    return dl;
}

int main(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR win = me->pr_WindowPtr;
    BPTR l, fh;

    me->pr_WindowPtr = (APTR)-1;
    if ((l = CreateDir((STRPTR)"RAM:zqldir")))
        UnLock(l);
    if ((fh = Open((STRPTR)"RAM:zqldir/afile", MODE_NEWFILE)))
        Close(fh);

    look("before");
    P_LONG("linked at the head", link_entry("ZQL", "RAM:zqldir", FALSE) != NULL);
    look("linked");
    P_LONG("unlinked", unlink_entry("ZQL"));
    look("unlinked");
    P_LONG("linked at the end", link_entry("ZQL", "RAM:zqldir", TRUE) != NULL);
    look("linked at the end");
    P_LONG("AssignLock(name, 0)", AssignLock((STRPTR)"ZQL", 0));
    look("AssignLock removed it");
    P_LONG("AssignLock", AssignLock((STRPTR)"ZQL", Lock((STRPTR)"RAM:zqldir", SHARED_LOCK)));
    look("AssignLock made it");
    P_LONG("unlinked", unlink_entry("ZQL"));
    look("AssignLock's entry unlinked by hand");
    P_LONG("RAM: still there", (l = Lock((STRPTR)"RAM:zqldir/afile", SHARED_LOCK)) != 0);
    if (l)
        UnLock(l);
    me->pr_WindowPtr = win;
    return 0;
}
