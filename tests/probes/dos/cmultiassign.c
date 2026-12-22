/*
 * Probe: the shell finds commands in every directory of a multi-directory
 * C: assign.  C: = an empty drawer + SYS:C, then System("copy ...").
 * lxa's shell looked only in the first directory (Lock("C:")), so
 * Commodore's Installer - whose disk has a c/ drawer that lxa puts in
 * front of SYS:C - could not run "copy" or "Execute" (Caligari24 install).
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <utility/tagitem.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static LONG exists(const char *name)
{
    BPTR l = Lock((STRPTR)name, ACCESS_READ);
    if (l)
        UnLock(l);
    return l != 0;
}

int main(void)
{
    struct TagItem tags[3];
    BPTR nil = Open((STRPTR)"NIL:", MODE_NEWFILE);
    BPTR empty, sysc, f;
    LONG rc;

    f = Open((STRPTR)"RAM:probe-cm-src", MODE_NEWFILE);
    Write(f, (APTR)"data\n", 5);
    Close(f);
    UnLock(CreateDir((STRPTR)"RAM:probe-cm-c"));

    empty = Lock((STRPTR)"RAM:probe-cm-c", ACCESS_READ);
    sysc = Lock((STRPTR)"SYS:C", ACCESS_READ);
    P_BOOL("assign C: empty drawer", AssignLock((STRPTR)"C", empty));
    P_BOOL("add SYS:C", AssignAdd((STRPTR)"C", DupLock(sysc)));

    tags[0].ti_Tag = SYS_Input;  tags[0].ti_Data = nil;
    tags[1].ti_Tag = SYS_Output; tags[1].ti_Data = nil;
    tags[2].ti_Tag = TAG_DONE;   tags[2].ti_Data = 0;
    rc = SystemTagList((STRPTR)"copy RAM:probe-cm-src RAM:probe-cm-dst", tags);
    P_LONG("System copy rc", rc);
    P_LONG("copied", exists("RAM:probe-cm-dst"));
    rc = SystemTagList((STRPTR)"lxa_nosuch_cmd", tags);
    P_LONG("unknown command rc", rc);

    /* C: is SYS:C again */
    P_BOOL("restore C:", AssignLock((STRPTR)"C", sysc));
    DeleteFile((STRPTR)"RAM:probe-cm-dst");
    DeleteFile((STRPTR)"RAM:probe-cm-src");
    DeleteFile((STRPTR)"RAM:probe-cm-c");
    Close(nil);
    return 0;
}
