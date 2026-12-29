/*
 * Probe: the file packets a program can send to a file system itself, with
 * DoPkt(): opening (ACTION_FINDINPUT, _FINDOUTPUT, _FINDUPDATE), the file
 * handle packets of dos 2.0, record locks, SAME_LOCK, links, INFO and the
 * volume's name.  On RAM: and on a FastFileSystem disk.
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

#ifndef ACTION_SAME_LOCK
#define ACTION_SAME_LOCK 40
#endif

static struct MsgPort *port;
static UBYTE *nb;
static char buf[32];

static LONG pk(const char *t, LONG type, LONG a, LONG b, LONG c, LONG d, int ptr)
{
    LONG r, e;

    SetIoErr(0);
    r = DoPkt(port, type, a, b, c, d, 0);
    e = IoErr();
    probe_s(t);
    probe_s(": ");
    /* a success is -1, 1 or 32, depending on the file system and packet */
    if (ptr && r)
        probe_s("set");
    else
        probe_dec(r);
    if (!r || (r == -1 && !ptr)) {
        probe_s(", IoErr ");
        probe_dec(e);
    }
    probe_ch('\n');
    return r;
}

static BSTR bs(const char *s)
{
    int n;

    for (n = 0; s[n]; n++)
        nb[n + 1] = s[n];
    nb[0] = n;
    nb[n + 1] = 0;
    return MKBADDR(nb);
}

static void files(const char *vol)
{
    struct FileHandle *fh = AllocDosObject(DOS_FILEHANDLE, NULL), *f2 = AllocDosObject(DOS_FILEHANDLE, NULL);
    struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
    struct InfoData *id = AllocVec(sizeof *id, MEMF_CLEAR);
    BPTR dir = Lock((STRPTR)vol, SHARED_LOCK), l, l2, f;

    port = ((struct FileLock *)BADDR(dir))->fl_Task;
    pk("FINDINPUT missing", ACTION_FINDINPUT, MKBADDR(fh), dir, bs("pf-none"), 0, 0);
    pk("FINDOUTPUT", ACTION_FINDOUTPUT, MKBADDR(fh), dir, bs("pf-a"), 0, 1);
    pk("WRITE", ACTION_WRITE, fh->fh_Arg1, (LONG)"0123456789", 10, 0, 0);
    pk("SEEK", ACTION_SEEK, fh->fh_Arg1, 2, OFFSET_BEGINNING, 0, 0);
    pk("SEEK behind the end", ACTION_SEEK, fh->fh_Arg1, 20, OFFSET_BEGINNING, 0, 0);
    pk("SET_FILE_SIZE 5", ACTION_SET_FILE_SIZE, fh->fh_Arg1, 5, OFFSET_BEGINNING, 0, 0);
    if (pk("EXAMINE_FH", ACTION_EXAMINE_FH, fh->fh_Arg1, MKBADDR(fib), 0, 0, 1)) {
        probe_dec(fib->fib_FileName[0]);
        fib->fib_FileName[5] = 0;
        probe_s(fib->fib_FileName + 1);
        probe_ch(' ');
        probe_dec(fib->fib_Size);
        probe_ch(' ');
        probe_dec(fib->fib_DirEntryType);
        probe_ch('\n');
    }
    l = pk("COPY_DIR_FH of a new file", ACTION_COPY_DIR_FH, fh->fh_Arg1, 0, 0, 0, 1);
    if (l) UnLock(l);
    l = pk("PARENT_FH", ACTION_PARENT_FH, fh->fh_Arg1, 0, 0, 0, 1);
    if (l) {
        pk("SAME_LOCK parent, volume", ACTION_SAME_LOCK, l, dir, 0, 0, 1);
        UnLock(l);
    }
    pk("CHANGE_MODE fh shared", ACTION_CHANGE_MODE, CHANGE_FH, MKBADDR(fh), MODE_OLDFILE, 0, 1);
    pk("END", ACTION_END, fh->fh_Arg1, 0, 0, 0, 1);
    pk("FINDINPUT", ACTION_FINDINPUT, MKBADDR(fh), dir, bs("pf-a"), 0, 1);
    pk("FINDINPUT again", ACTION_FINDINPUT, MKBADDR(f2), dir, bs("pf-a"), 0, 1);
    buf[5] = 0;
    pk("READ", ACTION_READ, fh->fh_Arg1, (LONG)buf, 20, 0, 0);
    probe_s(buf);
    probe_ch('\n');
    pk("LOCK_RECORD", ACTION_LOCK_RECORD, fh->fh_Arg1, 0, 3, REC_EXCLUSIVE_IMMED, 1);
    pk("LOCK_RECORD overlapping", ACTION_LOCK_RECORD, f2->fh_Arg1, 2, 3, REC_EXCLUSIVE_IMMED, 1);
    pk("LOCK_RECORD behind", ACTION_LOCK_RECORD, f2->fh_Arg1, 3, 3, REC_EXCLUSIVE_IMMED, 1);
    pk("FREE_RECORD other range", ACTION_FREE_RECORD, fh->fh_Arg1, 0, 2, 0, 1);
    pk("FREE_RECORD", ACTION_FREE_RECORD, fh->fh_Arg1, 0, 3, 0, 1);
    pk("FREE_RECORD second", ACTION_FREE_RECORD, f2->fh_Arg1, 3, 3, 0, 1);
    pk("END second", ACTION_END, f2->fh_Arg1, 0, 0, 0, 1);
    pk("END", ACTION_END, fh->fh_Arg1, 0, 0, 0, 1);
    pk("FINDUPDATE", ACTION_FINDUPDATE, MKBADDR(fh), dir, bs("pf-b"), 0, 1);
    pk("END", ACTION_END, fh->fh_Arg1, 0, 0, 0, 1);

    l = pk("LOCATE_OBJECT", ACTION_LOCATE_OBJECT, dir, bs("pf-a"), SHARED_LOCK, 0, 1);
    l2 = pk("LOCATE_OBJECT again", ACTION_LOCATE_OBJECT, dir, bs("PF-A"), SHARED_LOCK, 0, 1);
    pk("SAME_LOCK", ACTION_SAME_LOCK, l, l2, 0, 0, 1);
    pk("SAME_LOCK different", ACTION_SAME_LOCK, l, dir, 0, 0, 1);
    UnLock(l2);
    pk("CHANGE_MODE lock exclusive", ACTION_CHANGE_MODE, CHANGE_LOCK, l, EXCLUSIVE_LOCK, 0, 1);
    if (pk("FH_FROM_LOCK", ACTION_FH_FROM_LOCK, MKBADDR(fh), l, 0, 0, 1))
        pk("END", ACTION_END, fh->fh_Arg1, 0, 0, 0, 1);
    else
        UnLock(l);
    pk("INFO", ACTION_INFO, dir, MKBADDR(id), 0, 0, 1);
    probe_s("  state ");
    probe_dec(id->id_DiskState);
    probe_s(" bytes ");
    probe_dec(id->id_BytesPerBlock);
    probe_s(" volume ");
    probe_dec(id->id_VolumeNode != 0);
    probe_ch('\n');
    l = pk("CURRENT_VOLUME", ACTION_CURRENT_VOLUME, 0, 0, 0, 0, 1);
    pk("IS_FILESYSTEM", ACTION_IS_FILESYSTEM, 0, 0, 0, 0, 1);
    pk("MAKE_LINK hard", ACTION_MAKE_LINK, dir, bs("pf-l"), l = Lock((STRPTR)(vol[0] == 'R' ? "RAM:pf-a" : "FFS:pf-a"), SHARED_LOCK), LINK_HARD, 1);
    UnLock(l);
    pk("DELETE_OBJECT link", ACTION_DELETE_OBJECT, dir, bs("pf-l"), 0, 0, 1);
    pk("unknown packet", 4711, 0, 0, 0, 0, 0);
    pk("NIL", 0, 0, 0, 0, 0, 0);
    pk("DELETE_OBJECT", ACTION_DELETE_OBJECT, dir, bs("pf-a"), 0, 0, 1);
    pk("DELETE_OBJECT", ACTION_DELETE_OBJECT, dir, bs("pf-b"), 0, 0, 1);
    UnLock(dir);
    (void)f;
    FreeVec(id);
    fh->fh_Arg1 = f2->fh_Arg1 = 0;
    FreeDosObject(DOS_FILEHANDLE, fh);
    FreeDosObject(DOS_FILEHANDLE, f2);
    FreeDosObject(DOS_FIB, fib);
}

int main(void)
{
    BPTR l;

    ((struct Process *)FindTask(NULL))->pr_WindowPtr = (APTR)-1;
    nb = AllocVec(64, MEMF_CLEAR);
    probe_s("--- RAM disk\n");
    files("RAM:");
    l = Lock((STRPTR)"FFS:", SHARED_LOCK);
    if (l) {
        UnLock(l);
        probe_s("--- FastFileSystem\n");
        files("FFS:");
    }
    FreeVec(nb);
    return 0;
}
