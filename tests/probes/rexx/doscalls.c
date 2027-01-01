/*
 * Probe: the small DOS helpers of rexxsyslib.library: GetSpace, DOSRead,
 * DOSWrite, FindDevice, QueueF/StackF on a plain file and DOSCommand.
 * Output compared with AmigaOS 3.1.
 */
#include <dos/dosextens.h>
#include <rexx/rexxio.h>
#include "rexxprobe.h"
#include "rxcall.h"

static void dev(const char *name, int type)
{
    struct DosList *d = (struct DosList *)rx(L_FindDevice, name, 0, type, 0);
    UBYTE *b;
    int i;

    probe_s("FindDevice \"");
    probe_s(name);
    probe_s("\" ");
    probe_dec(type);
    if (!d) {
        probe_s(" NULL\n");
        return;
    }
    probe_s(" type ");
    probe_dec(d->dol_Type);
    probe_ch(' ');
    b = BADDR(d->dol_Name);
    for (i = 1; i <= b[0]; i++)
        probe_ch(b[i]);
    probe_ch('\n');
}

int main(void)
{
    static char b[40];
    static struct List list;
    struct IoBuff *f;
    UBYTE *m;
    BPTR fh;
    int i, sum = 0;

    RexxSysBase = (struct RxsLib *)OpenLibrary((STRPTR)"rexxsyslib.library", 0);
    if (!RexxSysBase)
        return 20;
    P_SECTION("space");
    m = (UBYTE *)rx(L_GetSpace, 0, 0, 40, 0);
    P_BOOL("A0 == D0", O_A0 == O_D0);
    if (m) {
        for (i = 0; i < 40; i++)
            sum += m[i];
        P_LONG("sum", sum);
        rx(L_FreeSpace, 0, m, 40, 0);
    }
    P_SECTION("read and write");
    fh = Open((STRPTR)"RAM:rxd", MODE_NEWFILE);
    P_LONG("DOSWrite", rx(L_DOSWrite, fh, "hello world", 11, 0));
    P_LONG("DOSWrite 0", rx(L_DOSWrite, fh, "hello world", 0, 0));
    Close(fh);
    fh = Open((STRPTR)"RAM:rxd", MODE_OLDFILE);
    P_LONG("DOSRead", rx(L_DOSRead, fh, b, 5, 0));
    P_LONG("DOSRead", rx(L_DOSRead, fh, b + 5, 30, 0));
    P_LONG("DOSRead", rx(L_DOSRead, fh, b + 20, 9, 0));
    Close(fh);
    probe_s(b);
    probe_ch('\n');
    P_SECTION("devices");
    dev("RAM", 0);
    dev("ram", 0);
    dev("RAM:", 0);
    dev("C", 1);
    dev("C", 0);
    dev("Ram Disk", 2);
    dev("RAM", 2);
    dev("NIX", 0);
    P_SECTION("queue");
    rx(L_InitList, &list, 0, 0, 0);
    f = (struct IoBuff *)rx(L_OpenF, &list, "RAM:rxd", RXIO_READ, "q");
    P_LONG("QueueF", rx(L_QueueF, f, "abc", 3, 0));
    P_LONG("StackF", rx(L_StackF, f, "abc", 3, 0));
    rx(L_CloseF, f, 0, 0, 0);
    P_SECTION("command");
    fh = Open((STRPTR)"RAM:rxd", MODE_NEWFILE);
    P_LONG("DOSCommand", rx(L_DOSCommand, "Echo one", fh, 0, 0));
    P_LONG("DOSCommand nix", rx(L_DOSCommand, "rxnix", fh, 0, 0));
    Close(fh);
    P_FILE("out", "RAM:rxd");
    DeleteFile((STRPTR)"RAM:rxd");
    CloseLibrary((struct Library *)RexxSysBase);
    return 0;
}
