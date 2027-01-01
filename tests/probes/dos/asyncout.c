/*
 * Probe: System() with SYS_Asynch closes the input and output it was
 * given when the command ends; a synchronous one leaves them open.
 */
#include <exec/types.h>
#include <exec/tasks.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static void check(const char *label, const char *cmd, BOOL async)
{
    BPTR in = Open((STRPTR)"NIL:", MODE_OLDFILE), out = Open((STRPTR)"RAM:ao", MODE_NEWFILE), f;
    LONG n, rc;
    char b[64];

    rc = SystemTags((STRPTR)cmd, SYS_Input, in, SYS_Output, out, async ? SYS_Asynch : TAG_IGNORE, TRUE, TAG_DONE);
    probe_s(label);
    P_LONG(" rc", rc);
    Delay(100);
    f = Open((STRPTR)"RAM:ao", MODE_OLDFILE);
    if (f) {
        n = Read(f, b, 63);
        b[n > 0 ? n : 0] = 0;
        Close(f);
        probe_s("  file: ");
        probe_s(b);
        probe_ch('\n');
    } else
        P_LONG("  Open, IoErr", IoErr());
    if (!async) {
        Close(in);
        Close(out);
    }
    P_LONG("  DeleteFile", DeleteFile((STRPTR)"RAM:ao") != 0);
}

int main(void)
{
    check("sync", "Echo one", FALSE);
    check("async", "Echo two", TRUE);
    check("async, unknown command", "aonix", TRUE);
    check("async, two commands", "Echo one\nEcho two", TRUE);
    return 0;
}
