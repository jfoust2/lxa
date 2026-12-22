/*
 * Probe: System() with one NIL: handle as both SYS_Input and SYS_Output
 * and SYS_UserShell, as Commodore's Installer 1.6 runs the commands of an
 * install script ("copy  X:c/lharc   ram:", "Execute ram:file").  lxa's
 * shell returned 10 for each and did nothing (Caligari24's install).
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

static int exists(const char *name)
{
    BPTR l = Lock((STRPTR)name, ACCESS_READ);
    if (l)
        UnLock(l);
    return l != 0;
}

static void run(const char *what, const char *cmd, BPTR in, BPTR out, LONG usershell)
{
    struct TagItem tags[4];
    LONG rc;

    tags[0].ti_Tag = SYS_Input;     tags[0].ti_Data = in;
    tags[1].ti_Tag = SYS_Output;    tags[1].ti_Data = out;
    tags[2].ti_Tag = SYS_UserShell; tags[2].ti_Data = usershell;
    tags[3].ti_Tag = TAG_DONE;      tags[3].ti_Data = 0;
    rc = SystemTagList((STRPTR)cmd, tags);
    probe_s(what);
    P_LONG(" rc", rc);
}

int main(void)
{
    BPTR nil = Open((STRPTR)"NIL:", MODE_NEWFILE);
    BPTR nil2 = Open((STRPTR)"NIL:", MODE_NEWFILE);
    BPTR f;

    DeleteFile((STRPTR)"RAM:probe-sn-a");
    DeleteFile((STRPTR)"RAM:probe-sn-b");
    DeleteFile((STRPTR)"RAM:probe-sn-c");
    DeleteFile((STRPTR)"RAM:probe-sn-d");
    f = Open((STRPTR)"RAM:probe-sn-src", MODE_NEWFILE);
    Write(f, (APTR)"data\n", 5);
    Close(f);

    run("same handle, user shell", "copy  RAM:probe-sn-src   RAM:probe-sn-a", nil, nil, TRUE);
    P_LONG("  copied", exists("RAM:probe-sn-a"));
    run("same handle, boot shell", "copy RAM:probe-sn-src RAM:probe-sn-b", nil, nil, FALSE);
    P_LONG("  copied", exists("RAM:probe-sn-b"));
    run("two handles, user shell", "copy RAM:probe-sn-src RAM:probe-sn-c", nil, nil2, TRUE);
    P_LONG("  copied", exists("RAM:probe-sn-c"));

    f = Open((STRPTR)"RAM:probe-sn-script", MODE_NEWFILE);
    Write(f, (APTR)"copy RAM:probe-sn-src RAM:probe-sn-d\n", 37);
    Close(f);
    run("same handle, Execute", "Execute RAM:probe-sn-script", nil, nil, TRUE);
    P_LONG("  copied", exists("RAM:probe-sn-d"));

    run("same handle, unknown command", "lxa_nosuch_cmd", nil, nil, TRUE);

    DeleteFile((STRPTR)"RAM:probe-sn-a");
    DeleteFile((STRPTR)"RAM:probe-sn-b");
    DeleteFile((STRPTR)"RAM:probe-sn-c");
    DeleteFile((STRPTR)"RAM:probe-sn-d");
    DeleteFile((STRPTR)"RAM:probe-sn-src");
    DeleteFile((STRPTR)"RAM:probe-sn-script");
    Close(nil2);
    Close(nil);
    return 0;
}
