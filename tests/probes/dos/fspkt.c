/*
 * Probe: the name-based file system packets, sent with DoPkt() to the
 * handler of T: (RAM:).  Programs from before dos 2.0 (LHArc 1.x sets
 * every extracted file's date with ACTION_SET_DATE) talk to the handler
 * directly.  Prints res1 (as TRUE/FALSE or non-NULL) and IoErr for each
 * packet and the resulting file data.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <string.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static BSTR bstr(const char *s, UBYTE *buf)
{
    LONG n = strlen(s);
    buf[0] = (UBYTE)n;
    CopyMem((APTR)s, buf + 1, n);
    return MKBADDR(buf);
}

static void res(const char *what, LONG r1)
{
    LONG e = IoErr();
    probe_s(what);
    probe_s(r1 ? " = TRUE" : " = FALSE");
    if (!r1)
    {
        /* (after a success the RAM handler leaves res2 as it was) */
        probe_s(", IoErr = ");
        probe_dec(e);
    }
    probe_ch('\n');
}

static void examine(const char *name, struct FileInfoBlock *fib, BOOL date)
{
    BPTR l = Lock((STRPTR)name, SHARED_LOCK);
    P_BOOL("  Lock", l != 0);
    if (!l)
        return;
    if (Examine(l, fib))
    {
        P_STR("  fib_FileName", fib->fib_FileName);
        P_LONG("  fib_DirEntryType", fib->fib_DirEntryType);
        P_HEX("  fib_Protection", fib->fib_Protection);
        if (date)
        {
            P_LONG("  ds_Days", fib->fib_Date.ds_Days);
            P_LONG("  ds_Minute", fib->fib_Date.ds_Minute);
            P_LONG("  ds_Tick", fib->fib_Date.ds_Tick);
        }
        P_STR("  fib_Comment", fib->fib_Comment);
    }
    UnLock(l);
}

int main(void)
{
    UBYTE *mem;
    UBYTE *n1, *n2, *n3;
    struct FileInfoBlock *fib;
    struct DateStamp *ds;
    struct MsgPort *port;
    BPTR dir, fh, l, l2;
    LONG r;

    mem = AllocVec(3 * 64 + sizeof(struct DateStamp), MEMF_CLEAR | MEMF_PUBLIC);
    fib = AllocDosObject(DOS_FIB, NULL);
    if (!mem || !fib)
    {
        P_BOOL("alloc", FALSE);
        return 20;
    }
    n1 = mem; n2 = mem + 64; n3 = mem + 128;
    ds = (struct DateStamp *)(mem + 192);

    DeleteFile((STRPTR)"T:pkt_a");
    DeleteFile((STRPTR)"T:pkt_b");
    DeleteFile((STRPTR)"T:pkt_d");
    fh = Open((STRPTR)"T:pkt_a", MODE_NEWFILE);
    if (!fh)
    {
        P_LONG("Open T:pkt_a failed, IoErr", IoErr());
        return 20;
    }
    Write(fh, (APTR)"hello\n", 6);
    Close(fh);

    dir = Lock((STRPTR)"T:", SHARED_LOCK);
    if (!dir)
    {
        P_LONG("Lock T: failed, IoErr", IoErr());
        return 20;
    }
    port = ((struct FileLock *)BADDR(dir))->fl_Task;
    P_BOOL("handler port", port != NULL);

    P_SECTION("DeviceProc of a relative name");
    {
        BPTR olddir = CurrentDir(dir);
        struct MsgPort *dport = DeviceProc((STRPTR)"pkt_a");
        LONG e = IoErr();
        struct DevProc *dvp;

        P_BOOL("DeviceProc(\"pkt_a\") = the handler", dport == port);
        P_BOOL("  IoErr = the current directory", e == (LONG)dir);
        dvp = GetDeviceProc((STRPTR)"pkt_a", NULL);
        P_BOOL("GetDeviceProc", dvp != NULL);
        if (dvp)
        {
            P_BOOL("  dvp_Port = the handler", dvp->dvp_Port == port);
            P_BOOL("  dvp_Lock = the current directory", dvp->dvp_Lock == dir);
            P_HEX("  dvp_Flags", dvp->dvp_Flags);
            FreeDeviceProc(dvp);
        }
        dport = DeviceProc((STRPTR)"T:pkt_a");
        P_BOOL("DeviceProc(\"T:pkt_a\") = the handler", dport == port);
        CurrentDir(olddir);
    }

    P_SECTION("ACTION_SET_DATE");
    ds->ds_Days = 5000; ds->ds_Minute = 61; ds->ds_Tick = 1234;
    r = DoPkt(port, ACTION_SET_DATE, 0, dir, bstr("pkt_a", n1), (LONG)ds, 0);
    res("SET_DATE", r);
    examine("T:pkt_a", fib, TRUE);
    r = DoPkt(port, ACTION_SET_DATE, 0, dir, bstr("nonexistent", n1), (LONG)ds, 0);
    res("SET_DATE missing", r);

    P_SECTION("ACTION_SET_PROTECT");
    r = DoPkt(port, ACTION_SET_PROTECT, 0, dir, bstr("pkt_a", n1), FIBF_DELETE | FIBF_ARCHIVE, 0);
    res("SET_PROTECT", r);
    examine("T:pkt_a", fib, TRUE);
    DoPkt(port, ACTION_SET_PROTECT, 0, dir, bstr("pkt_a", n1), 0, 0);

    P_SECTION("ACTION_SET_COMMENT");
    r = DoPkt(port, ACTION_SET_COMMENT, 0, dir, bstr("pkt_a", n1), bstr("a comment", n2), 0);
    res("SET_COMMENT", r);
    examine("T:pkt_a", fib, TRUE);

    P_SECTION("locks");
    l = DoPkt(port, ACTION_LOCATE_OBJECT, dir, bstr("pkt_a", n1), SHARED_LOCK, 0, 0);
    res("LOCATE_OBJECT", l);
    if (l)
    {
        r = DoPkt(port, ACTION_EXAMINE_OBJECT, l, MKBADDR(fib), 0, 0, 0);
        res("EXAMINE_OBJECT", r);
        P_STR("  fib_FileName", fib->fib_FileName);
        P_LONG("  fib_Size", fib->fib_Size);
        l2 = DoPkt(port, ACTION_COPY_DIR, l, 0, 0, 0, 0);
        res("COPY_DIR", l2);
        if (l2)
            res("FREE_LOCK copy", DoPkt(port, ACTION_FREE_LOCK, l2, 0, 0, 0, 0));
        l2 = DoPkt(port, ACTION_PARENT, l, 0, 0, 0, 0);
        res("PARENT", l2);
        if (l2)
        {
            r = DoPkt(port, ACTION_EXAMINE_OBJECT, l2, MKBADDR(fib), 0, 0, 0);
            res("EXAMINE_OBJECT parent", r);
            P_LONG("  fib_DirEntryType > 0", fib->fib_DirEntryType > 0);
            DoPkt(port, ACTION_FREE_LOCK, l2, 0, 0, 0, 0);
        }
        res("FREE_LOCK", DoPkt(port, ACTION_FREE_LOCK, l, 0, 0, 0, 0));
    }
    r = DoPkt(port, ACTION_EXAMINE_OBJECT, dir, MKBADDR(fib), 0, 0, 0);
    res("EXAMINE_OBJECT dir", r);
    {
        LONG found = 0, count = 0;
        while (count < 200 && DoPkt(port, ACTION_EXAMINE_NEXT, dir, MKBADDR(fib), 0, 0, 0))
        {
            count++;
            if (fib->fib_FileName[0] == 5 && !strncmp(fib->fib_FileName + 1, "pkt_a", 5))
                found = 1;
        }
        P_BOOL("EXAMINE_NEXT found pkt_a as a BCPL string", found);
        P_LONG("EXAMINE_NEXT end IoErr", IoErr());
    }
    l = DoPkt(port, ACTION_LOCATE_OBJECT, dir, bstr("nonexistent", n1), SHARED_LOCK, 0, 0);
    res("LOCATE_OBJECT missing", l);

    P_SECTION("ACTION_CREATE_DIR / RENAME / DELETE");
    l = DoPkt(port, ACTION_CREATE_DIR, dir, bstr("pkt_d", n1), 0, 0, 0);
    res("CREATE_DIR", l);
    if (l)
        UnLock(l);
    examine("T:pkt_d", fib, FALSE);
    r = DoPkt(port, ACTION_RENAME_OBJECT, dir, bstr("pkt_a", n1), dir, bstr("pkt_b", n3), 0);
    res("RENAME_OBJECT", r);
    P_BOOL("  pkt_b exists", (l = Lock((STRPTR)"T:pkt_b", SHARED_LOCK)) != 0);
    if (l)
        UnLock(l);
    r = DoPkt(port, ACTION_DELETE_OBJECT, dir, bstr("pkt_b", n1), 0, 0, 0);
    res("DELETE_OBJECT", r);
    r = DoPkt(port, ACTION_DELETE_OBJECT, dir, bstr("pkt_d", n1), 0, 0, 0);
    res("DELETE_OBJECT dir", r);
    r = DoPkt(port, ACTION_DELETE_OBJECT, dir, bstr("pkt_b", n1), 0, 0, 0);
    res("DELETE_OBJECT missing", r);

    P_SECTION("other");
    r = DoPkt(port, ACTION_FLUSH, 0, 0, 0, 0, 0);
    res("FLUSH", r);
    r = DoPkt(port, 9999, 0, 0, 0, 0, 0);
    res("unknown action", r);

    UnLock(dir);
    FreeDosObject(DOS_FIB, fib);
    FreeVec(mem);
    return 0;
}
