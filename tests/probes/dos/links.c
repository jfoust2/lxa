/*
 * Probe: hard links (MakeLink(), ReadLink()), record locks through
 * dos.library, the CLI table, and the buffered output calls PutStr(), WriteChars(), VPrintf().
 * On RAM: and on a FastFileSystem disk.
 * rdd: volume FFS
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/record.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static char buf[128], pa[64], pb[64];
static const char *vol;

static LONG r(const char *t, LONG v)
{
    LONG e = IoErr();

    probe_s(t);
    probe_s(": ");
    probe_dec(v);
    if (!v) {
        probe_s(", IoErr ");
        probe_dec(e);
    }
    probe_ch('\n');
    SetIoErr(0);
    return v;
}

static char *p(char *d, const char *n)
{
    char *s = d;
    const char *v = vol;

    while (*v) *s++ = *v++;
    while (*n) *s++ = *n++;
    *s = 0;
    return d;
}

static void put(const char *n, const char *t)
{
    BPTR f = Open((STRPTR)p(pa, n), MODE_NEWFILE);
    int k;

    if (!f) { r("open for writing", 0); return; }
    for (k = 0; t[k]; k++)
        ;
    Write(f, (APTR)t, k);
    Close(f);
}

static void show(const char *n)
{
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    BPTR l = Lock((STRPTR)p(pa, n), SHARED_LOCK), f;
    LONG k;

    probe_s("  ");
    probe_s(n);
    if (!l) {
        probe_s(" no lock, IoErr ");
        probe_dec(IoErr());
    } else {
        Examine(l, fib);
        probe_s(" lock: ");
        probe_s(fib->fib_FileName);
        probe_s(" type ");
        probe_dec(fib->fib_DirEntryType);
        probe_s(" size ");
        probe_dec(fib->fib_Size);
        NameFromLock(l, (STRPTR)buf, 128);
        probe_s(" name ");
        probe_s(buf);
        UnLock(l);
    }
    f = Open((STRPTR)pa, MODE_OLDFILE);
    if (f) {
        k = Read(f, buf, 20);
        buf[k < 0 ? 0 : k] = 0;
        probe_s(" text ");
        probe_s(buf);
        Close(f);
    } else {
        probe_s(" no open, IoErr ");
        probe_dec(IoErr());
    }
    probe_ch('\n');
    SetIoErr(0);
    FreeDosObject(DOS_FIB, fib);
}

/* (the entry types of links, links to directories and soft links are left
 * out: lxa makes a link of the host's file system, see the roadmap) */
static void links(void)
{
    BPTR l, d;
    struct DevProc *dvp;

    put("lk-a", "alpha");
    l = Lock((STRPTR)p(pb, "lk-a"), SHARED_LOCK);
    r("MakeLink hard", MakeLink((STRPTR)p(pa, "lk-h"), l, LINK_HARD));
    /* (IoErr is 203 on RAM:, 202 on FFS while the target is locked) */
    r("MakeLink hard, exists", MakeLink((STRPTR)p(pa, "lk-h"), l, LINK_HARD) ? 1 : (SetIoErr(0), 0));
    UnLock(l);
    show("lk-a");
    dvp = GetDeviceProc((STRPTR)vol, NULL);
    d = Lock((STRPTR)vol, SHARED_LOCK);
    if (dvp && vol[0] != 'R') {
        r("ReadLink of a file", ReadLink(dvp->dvp_Port, d, (STRPTR)"lk-a", (STRPTR)buf, 128));
        r("ReadLink of nothing", ReadLink(dvp->dvp_Port, d, (STRPTR)"lk-none", (STRPTR)buf, 128));
    }
    FreeDeviceProc(dvp);
    UnLock(d);
    r("DeleteFile lk-a", DeleteFile((STRPTR)p(pa, "lk-a")));
    show("lk-a");
    show("lk-h");
    r("DeleteFile lk-h", DeleteFile((STRPTR)p(pa, "lk-h")));
}

static void records(void)
{
    static const struct { ULONG o, l, m; } t[] = { { 0, 4, REC_EXCLUSIVE }, { 3, 4, REC_EXCLUSIVE }, { 3, 4, REC_SHARED },
        { 4, 4, REC_SHARED }, { 0, 0, REC_EXCLUSIVE_IMMED }, { 100, 5, REC_SHARED_IMMED }, { 1, 1, 9 } };
    struct RecordLock ra[3];
    BPTR a, b;
    int i;

    put("lk-r", "0123456789");
    a = Open((STRPTR)p(pa, "lk-r"), MODE_OLDFILE);
    b = Open((STRPTR)pa, MODE_OLDFILE);
    SetIoErr(0);
    r("LockRecord a 0-3 exclusive", LockRecord(a, 0, 4, REC_EXCLUSIVE, 0));
    r("LockRecord a again", LockRecord(a, 0, 4, REC_EXCLUSIVE, 0));
    for (i = 0; i < 7; i++) {
        LONG v;

        probe_s("b ");
        probe_dec(t[i].o);
        probe_ch('+');
        probe_dec(t[i].l);
        probe_s(" mode ");
        probe_dec(t[i].m);
        if ((v = r("", LockRecord(b, t[i].o, t[i].l, t[i].m, 5))))
            r("  UnLockRecord", UnLockRecord(b, t[i].o, t[i].l));
    }
    r("UnLockRecord wrong length", UnLockRecord(a, 0, 3));
    r("UnLockRecord by b", UnLockRecord(b, 0, 4));
    r("UnLockRecord", UnLockRecord(a, 0, 4));
    r("UnLockRecord again", UnLockRecord(a, 0, 4));
    r("LockRecord a shared", LockRecord(a, 0, 4, REC_SHARED, 0));
    r("LockRecord b shared", LockRecord(b, 0, 4, REC_SHARED, 0));
    r("UnLockRecord", UnLockRecord(a, 0, 4));
    r("UnLockRecord", UnLockRecord(b, 0, 4));
    ra[0].rec_FH = a; ra[0].rec_Offset = 0; ra[0].rec_Length = 2; ra[0].rec_Mode = REC_EXCLUSIVE;
    ra[1].rec_FH = b; ra[1].rec_Offset = 2; ra[1].rec_Length = 2; ra[1].rec_Mode = REC_EXCLUSIVE;
    ra[2].rec_FH = 0;
    r("LockRecords", LockRecords(ra, 0));
    r("UnLockRecords", UnLockRecords(ra));
    ra[1].rec_Offset = 1;
    r("LockRecords, conflict", LockRecords(ra, 0) != 0 ? 1 : (SetIoErr(0), 0));
    r("LockRecord a after it", LockRecord(a, 0, 2, REC_EXCLUSIVE, 0));
    /* (3.1 keeps the locks of a closed handle for ever; lxa frees them) */
    Close(a);
    Close(b);
    DeleteFile((STRPTR)pa);
}

int main(void)
{
    BPTR l;

    ((struct Process *)FindTask(NULL))->pr_WindowPtr = (APTR)-1;
    probe_s("--- RAM disk\n");
    vol = "RAM:";
    links();
    records();
    l = Lock((STRPTR)"FFS:", SHARED_LOCK);
    if (l) {
        UnLock(l);
        probe_s("--- FastFileSystem\n");
        vol = "FFS:";
        links();
        records();
    }
    probe_s("--- output\n");
    {
        LONG arg[2] = { 42, (LONG)"text" };
        LONG v;

        v = PutStr((STRPTR)"PutStr\n"); Flush(Output()); r("PutStr", v);
        v = PutStr((STRPTR)""); r("PutStr empty", v);
        v = WriteChars((STRPTR)"abc\n", 4); Flush(Output()); r("WriteChars", v);
        v = WriteChars((STRPTR)"abc", 0); r("WriteChars 0", v);
        v = VPrintf((STRPTR)"%ld %s\n", arg); Flush(Output()); r("VPrintf", v);
    }
    probe_s("--- processes\n");
    r("MaxCli > 0", MaxCli() > 0);
    r("FindCliProc(0)", FindCliProc(0) != 0);
    r("FindCliProc(99)", FindCliProc(99) != 0);
    r("FindCliProc(own)", (APTR)FindCliProc(((struct Process *)FindTask(NULL))->pr_TaskNum) == (APTR)FindTask(NULL));
    return 0;
}
