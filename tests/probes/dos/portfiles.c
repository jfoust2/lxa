/*
 * Probe: SER: and PAR: as files.  ARexx scripts open "SER:" to drive a
 * video recorder; lxa asked for a volume of that name.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static void port(const char *name)
{
    static const LONG modes[] = { MODE_OLDFILE, MODE_NEWFILE, MODE_READWRITE };
    BPTR f, g, l;
    int i;

    P_SECTION(name);
    for (i = 0; i < 3; i++) {
        SetIoErr(0);
        f = Open((STRPTR)name, modes[i]);
        P_BOOL("open", f != 0);
        P_LONG("IoErr", IoErr());
        if (!f)
            continue;
        P_LONG("IsInteractive", IsInteractive(f));
        if (i == 1) {
            SetIoErr(0);
            g = Open((STRPTR)name, MODE_NEWFILE);
            P_BOOL("second open", g != 0);
            P_LONG("IoErr", IoErr());
            if (g)
                Close(g);
            SetIoErr(0);
            P_LONG("Seek", Seek(f, 0, OFFSET_BEGINNING));
            P_LONG("IoErr", IoErr());
        }
        P_LONG("Close", Close(f));
    }
    SetIoErr(0);
    l = Lock((STRPTR)name, ACCESS_READ);
    P_BOOL("Lock", l != 0);
    P_LONG("IoErr", IoErr());
    if (l)
        UnLock(l);
    SetIoErr(0);
    P_BOOL("DeleteFile", DeleteFile((STRPTR)name));
    P_LONG("IoErr", IoErr());
}

int main(void)
{
    BPTR f;

    port("SER:");
    port("PAR:");
    f = Open((STRPTR)"SER:", MODE_NEWFILE);
    if (f) {
        P_LONG("Write SER:", Write(f, "abc", 3));
        Close(f);
    }
    f = Open((STRPTR)"CON:0/0/200/50/x", MODE_NEWFILE);
    if (f) {
        P_LONG("CON: IsInteractive", IsInteractive(f));
        Close(f);
    }
    return 0;
}
