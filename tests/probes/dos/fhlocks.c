/*
 * Probe: file handles and locks turned into each other, on a file, a
 * directory and NIL: (OpenFromLock, DupLockFromFH, ParentOfFH, NameFromFH,
 * ExamineFH, ChangeMode, SetFileSize, SetFileDate, SetProtection, Inhibit,
 * IsFileSystem).  Prints each result and IoErr().  "rdd: volume FFS"
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

/* on the RAM disk and on a FastFileSystem volume "FFS": each file system has its
 * own rules (without such a volume the second part is skipped) */
static STRPTR F, D;

static char buf[256];

/* a result as 0, -1, 1 or a number, with IoErr() */
static void r(const char *what, LONG v, int ptr)
{
    LONG e = IoErr();

    probe_s(what);
    probe_s(": ");
    if (ptr)
        probe_s(v ? "set" : "0");
    else
        probe_dec(v);
    probe_s(", IoErr ");
    probe_dec(e);
    probe_ch('\n');
    SetIoErr(0);
}

static void name(BPTR fh, LONG len)
{
    LONG v;

    buf[0] = 0;
    v = NameFromFH(fh, (STRPTR)buf, len);
    r("  NameFromFH", v, 0);
    if (v) {
        probe_s("  ");
        probe_s(buf);
        probe_ch('\n');
    }
}

static void fib(BPTR fh)
{
    struct FileInfoBlock *f = AllocDosObject(DOS_FIB, NULL);
    LONG v;

    SetIoErr(0);
    v = ExamineFH(fh, f);
    r("  ExamineFH", v, 0);
    if (v) {
        probe_s("  ");
        probe_s((char *)f->fib_FileName);
        probe_s(" type ");
        probe_dec(f->fib_DirEntryType);
        probe_s(" size ");
        probe_dec(f->fib_Size);
        probe_s(" blocks ");
        probe_dec(f->fib_NumBlocks);
        probe_ch('\n');
    }
    FreeDosObject(DOS_FIB, f);
    SetIoErr(0);
}

static void handle(const char *title, BPTR fh)
{
    BPTR l, p, g;

    probe_s(title);
    probe_ch('\n');
    if (!fh)
        return;
    name(fh, 256);
    name(fh, 6);
    fib(fh);
    l = DupLockFromFH(fh);
    r("  DupLockFromFH", l, 1);
    if (l) {
        g = OpenFromLock(l);
        r("  OpenFromLock of it", g, 1);
        if (g)
            Close(g);
        else
            UnLock(l);
        SetIoErr(0);
    }
    p = ParentOfFH(fh);
    r("  ParentOfFH", p, 1);
    if (p)
        UnLock(p);
}

static void setsize(BPTR fh, LONG pos, LONG mode, const char *t)
{
    r(t, SetFileSize(fh, pos, mode), 0);
    r("    then position", Seek(fh, 0, OFFSET_CURRENT), 0);
}

static void files(void)
{
    struct DateStamp ds = { 5000, 600, 100 };
    BPTR f, g, l;

    f = Open(F, MODE_NEWFILE);
    Write(f, "0123456789", 10);
    SetIoErr(0);
    handle("new file", f);
    Close(f);
    f = Open(F, MODE_OLDFILE);
    SetIoErr(0);
    handle("old file", f);

    g = Open(F, MODE_OLDFILE);
    r("second MODE_OLDFILE", g, 1);
    if (g) Close(g);
    SetIoErr(0);
    g = Open(F, MODE_READWRITE);
    r("MODE_READWRITE while open", g, 1);
    if (g) Close(g);
    SetIoErr(0);
    g = Open(F, MODE_NEWFILE);
    r("MODE_NEWFILE while open", g, 1);
    if (g) Close(g);
    SetIoErr(0);
    r("DeleteFile while open", DeleteFile(F), 0);
    /* (FastFileSystem leaves IoErr() at -1 after this Write()) */
    probe_s("write through MODE_OLDFILE: ");
    probe_dec(Write(f, "ab", 2));
    probe_ch('\n');
    SetIoErr(0);
    r("ChangeMode exclusive", ChangeMode(CHANGE_FH, f, EXCLUSIVE_LOCK), 0);
    l = Lock(F, SHARED_LOCK);
    r("Lock then", l, 1);
    if (l) UnLock(l);
    SetIoErr(0);
    r("ChangeMode shared", ChangeMode(CHANGE_FH, f, SHARED_LOCK), 0);
    l = Lock(F, SHARED_LOCK);
    r("Lock then", l, 1);
    r("ChangeMode exclusive with a lock", ChangeMode(CHANGE_FH, f, EXCLUSIVE_LOCK), 0);
    r("ChangeMode lock exclusive", ChangeMode(CHANGE_LOCK, l, EXCLUSIVE_LOCK), 0);
    if (l) UnLock(l);
    Close(f);
    SetIoErr(0);

    f = Open(F, MODE_READWRITE);
    r("MODE_READWRITE", f, 1);
    r("Seek 8", Seek(f, 8, OFFSET_BEGINNING), 0);
    setsize(f, 4, OFFSET_BEGINNING, "size 4 from the start");
    setsize(f, 20, OFFSET_BEGINNING, "size 20 from the start");
    setsize(f, -5, OFFSET_END, "size -5 from the end");
    r("Seek 3", Seek(f, 3, OFFSET_BEGINNING), 0);
    setsize(f, 2, OFFSET_CURRENT, "size +2 from here");
    setsize(f, -9, OFFSET_CURRENT, "size -9 from here");
    setsize(f, 1, 7, "size, bad mode");
    r("Seek past the end", Seek(f, 100, OFFSET_BEGINNING), 0);
    r("Seek before the start", Seek(f, -1, OFFSET_BEGINNING), 0);
    r("SetFileDate while open", SetFileDate(F, &ds), 0);
    r("SetProtection while open", SetProtection(F, FIBF_DELETE), 0);
    r("SetComment while open", SetComment(F, (STRPTR)"x"), 0);
    Close(f);
    SetIoErr(0);
    r("DeleteFile protected", DeleteFile(F), 0);
    SetProtection(F, FIBF_WRITE);
    SetIoErr(0);
    f = Open(F, MODE_OLDFILE);
    r("open, write protected", f, 1);
    r("Write", Write(f, "x", 1), 0);
    if (f) Close(f);
    SetIoErr(0);
    f = Open(F, MODE_NEWFILE);
    r("MODE_NEWFILE, write protected", f, 1);
    if (f) Close(f);
    SetProtection(F, FIBF_READ);
    SetIoErr(0);
    f = Open(F, MODE_OLDFILE);
    r("open, read protected", f, 1);
    if (f) {
        r("Read", Read(f, buf, 1), 0);
        Close(f);
    }
    SetProtection(F, 0);

    l = CreateDir(D);
    SetIoErr(0);
    r("CreateDir again", CreateDir(D), 1);
    g = Lock(D, SHARED_LOCK);
    r("Lock of the created directory", g, 1);
    if (g) UnLock(g);
    SetIoErr(0);
    if (l) UnLock(l);
    l = Lock(D, SHARED_LOCK);
    f = OpenFromLock(l);
    r("OpenFromLock of a directory", f, 1);
    if (f) Close(f); else UnLock(l);
    SetIoErr(0);
    f = Open(D, MODE_OLDFILE);
    r("Open of a directory", f, 1);
    if (f) Close(f);
    SetIoErr(0);
    f = Open(D, MODE_NEWFILE);
    r("MODE_NEWFILE of a directory", f, 1);
    if (f) Close(f);
    r("SetFileDate of nothing", SetFileDate((STRPTR)"T:nosuch", &ds), 0);
    DeleteFile(D);
    l = Lock(F, EXCLUSIVE_LOCK);
    SetIoErr(0);
    f = OpenFromLock(l);
    r("OpenFromLock of an exclusive lock", f, 1);
    if (f) {
        g = Lock(F, SHARED_LOCK);
        r("Lock then", g, 1);
        if (g) UnLock(g);
        Close(f);
    } else
        UnLock(l);
    DeleteFile(F);
}

int main(void)
{
    static const char *fsn[] = { "", "fhlocks", "*", "CONSOLE:", "CON:", "RAW:", "PIPE:", "SYS:", "SYS:C", "RAM:", "T:",
                                 "NIL:", "SER:", "PAR:", "PRT:", "C:", "SYS:nosuch", "nosuch" };
    BPTR f, l;
    int i;

    ((struct Process *)FindTask(NULL))->pr_WindowPtr = (APTR)-1;
    for (i = 0; i < sizeof fsn / sizeof *fsn; i++) {
        SetIoErr(0);
        r(fsn[i], IsFileSystem((STRPTR)fsn[i]), 0);
    }

    probe_s("--- RAM disk\n");
    F = (STRPTR)"RAM:probe-fhl";
    D = (STRPTR)"RAM:probe-dir";
    files();
    if (!(l = Lock((STRPTR)"FFS:", SHARED_LOCK))) {
        probe_s("no volume FFS:\n");
        return 0;
    }
    UnLock(l);
    probe_s("--- FastFileSystem\n");
    F = (STRPTR)"FFS:probe-fhl";
    D = (STRPTR)"FFS:probe-dir";
    files();
    /* the root of a volume (MODE_NEWFILE: 203 on this disk, 212 on the
     * shared folder that is the reference's hard disk) */
    for (i = 0; i < 6; i++) {
        static const char *const n[] = { "RAM:", "FFS:" };
        static const LONG m[] = { MODE_OLDFILE, MODE_NEWFILE, MODE_READWRITE };

        if (i == 4)
            continue;
        SetIoErr(0);
        f = Open((STRPTR)n[i / 3], m[i % 3]);
        probe_s(n[i / 3]);
        probe_dec(m[i % 3]);
        r(" Open", f, 1);
        if (f)
            Close(f);
    }
    SetIoErr(0);
    l = Lock((STRPTR)"NIL:", SHARED_LOCK);
    r("Lock NIL:", l, 1);
    if (l) UnLock(l);
    f = Open((STRPTR)"NIL:", MODE_READWRITE);
    r("Open NIL: read/write", f, 1);
    if (f) {
        r("Write", Write(f, "x", 1), 0);
        r("Read", Read(f, buf, 1), 0);
        r("Seek", Seek(f, 0, OFFSET_BEGINNING), 0);
        r("SetFileSize", SetFileSize(f, 0, OFFSET_BEGINNING), 0);
        r("Flush", Flush(f), 0);
        r("WaitForChar", WaitForChar(f, 1000), 0);
        r("FGetC", FGetC(f), 0);
        name(f, 256);
#ifdef HANGS
        handle("NIL:", f);       /* 3.1: ExamineFH() never returns */
#endif
        r("Close", Close(f), 0);
    }
    r("Close(0)", Close(0), 0);
    r("NameFromLock(0)", NameFromLock(0, (STRPTR)buf, 256), 0);
    probe_s(buf);
    probe_ch('\n');
    r("DupLock(0)", DupLock(0), 1);
    r("SameLock(0,0)", SameLock(0, 0), 0);
    r("ParentDir(0)", ParentDir(0), 1);
    return 0;
}
