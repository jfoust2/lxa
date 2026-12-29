/*
 * Probe: StartNotify()/EndNotify(): how many notifications a program gets
 * for what it does to a file and to a directory, by message and by signal,
 * on the RAM disk and on a FastFileSystem volume.  "rdd: volume FFS"
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/notify.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static struct MsgPort *port;
static struct NotifyRequest fr, dr;
static char vol[8], fn[40], dn[40], gn[40], sn[40];

static void path(char *to, const char *leaf)
{
    char *v = vol;

    while (*v)
        *to++ = *v++;
    while ((*to++ = *leaf++))
        ;
}

/* the notifications since the last call: f = file, d = directory */
static void got(const char *t)
{
    struct NotifyMessage *m;
    int i;

    probe_s(t);
    probe_s(":");
    for (i = 0; i < 2; i++) {       /* also what the replies set off */
    Delay(10);
    while ((m = (struct NotifyMessage *)GetMsg(port))) {
        probe_s(m->nm_NReq == &fr ? " f" : m->nm_NReq == &dr ? " d" : " ?");
        /* (a real FastFileSystem disk leaves nm_Code 0; the hard disks of
         * FS-UAE and lxa's drives have the documented NOTIFY_CODE) */
        if (m->nm_Class != NOTIFY_CLASS || (m->nm_Code != NOTIFY_CODE && m->nm_Code != 0)) {
            probe_ch('(');
            probe_hex(m->nm_Class, 8);
            probe_ch(' ');
            probe_hex(m->nm_Code, 4);
            probe_ch(')');
        }
        ReplyMsg((struct Message *)m);
    }
    }
    probe_ch('\n');
}

static void ok(const char *t, LONG v)
{
    LONG e = IoErr();

    probe_s(t);
    probe_s(" -> ");
    probe_dec(v);
    if (!v) {
        probe_s(", IoErr ");
        probe_dec(e);
    }
    probe_ch('\n');
}

static void start(struct NotifyRequest *r, char *name, ULONG flags)
{
    UBYTE *p = (UBYTE *)r;
    int i;

    for (i = 0; i < sizeof *r; i++)
        p[i] = 0;
    r->nr_Name = (STRPTR)name;
    r->nr_Flags = flags;
    r->nr_stuff.nr_Msg.nr_Port = port;
    ok("StartNotify", StartNotify(r));
}

static void run(const char *v)
{
    static struct DateStamp ds = { 5000, 600, 100 };
    int i;
    BPTR f, l;

    for (i = 0; v[i]; i++)
        vol[i] = v[i];
    vol[i] = 0;
    path(fn, "probe-nd/file");
    path(gn, "probe-nd/other");
    path(sn, "probe-nd/other/x");
    path(dn, "probe-nd");
    probe_s("--- ");
    probe_s(v);
    probe_ch('\n');
    l = CreateDir((STRPTR)dn);
    if (l)
        UnLock(l);
    start(&fr, fn, NRF_SEND_MESSAGE);
    start(&dr, dn, NRF_SEND_MESSAGE);
    probe_s("full name set ");
    probe_dec(fr.nr_FullName != 0);
    probe_s(", handler set ");
    probe_dec(fr.nr_Handler != 0);
    probe_ch('\n');
    got("start");
    f = Open((STRPTR)fn, MODE_NEWFILE);
    got("create");
    Write(f, "hello", 5);
    got("write");
    Close(f);
    got("close");
    f = Open((STRPTR)fn, MODE_OLDFILE);
    got("open to read");
    Close(f);
    got("close after nothing");
    f = Open((STRPTR)fn, MODE_OLDFILE);
    Write(f, "abc", 3);
    Close(f);
    got("write through MODE_OLDFILE");
    f = Open((STRPTR)fn, MODE_READWRITE);
    SetFileSize(f, 2, OFFSET_BEGINNING);
    Close(f);
    got("SetFileSize");
    SetComment((STRPTR)fn, (STRPTR)"c");
    got("SetComment");
    SetProtection((STRPTR)fn, FIBF_SCRIPT);
    got("SetProtection");
    SetFileDate((STRPTR)fn, &ds);
    got("SetFileDate");
    Rename((STRPTR)fn, (STRPTR)gn);
    got("rename away");
    Rename((STRPTR)gn, (STRPTR)fn);
    got("rename back");
    f = Open((STRPTR)gn, MODE_NEWFILE);
    Close(f);
    got("another file");
    DeleteFile((STRPTR)gn);
    got("delete it");
    DeleteFile((STRPTR)fn);
    got("delete");
    l = CreateDir((STRPTR)gn);
    if (l)
        UnLock(l);
    got("make a directory");
    f = Open((STRPTR)sn, MODE_NEWFILE);
    Close(f);
    got("a file in it");
    DeleteFile((STRPTR)sn);
    DeleteFile((STRPTR)gn);
    got("delete both");
    f = Open((STRPTR)fn, MODE_READWRITE);
    Close(f);
    got("create with MODE_READWRITE");
    f = Open((STRPTR)fn, MODE_NEWFILE);
    got("open MODE_NEWFILE again");
    Close(f);
    got("close");
    f = Open((STRPTR)fn, MODE_OLDFILE);
    Write(f, "abc", 3);
    Flush(f);
    got("write and Flush");
    EndNotify(&fr);
    Close(f);
    got("EndNotify before Close");
    start(&fr, fn, NRF_SEND_MESSAGE);
    f = Open((STRPTR)fn, MODE_NEWFILE);
    Close(f);
    Delay(10);
    EndNotify(&fr);
    /* (FastFileSystem leaves the message of the ended request at the port) */
    if (v[0] == 'R')
        got("EndNotify with a message waiting");
    else {
        struct Message *m;

        while ((m = GetMsg(port)))
            ReplyMsg(m);
    }
    DeleteFile((STRPTR)fn);
    got("delete unwatched");
    EndNotify(&dr);

    f = Open((STRPTR)fn, MODE_NEWFILE);
    Close(f);
    got("after EndNotify");
    start(&fr, fn, NRF_SEND_MESSAGE | NRF_NOTIFY_INITIAL);
    got("NRF_NOTIFY_INITIAL");
    EndNotify(&fr);
    start(&fr, fn, NRF_SEND_MESSAGE | NRF_WAIT_REPLY);
    SetComment((STRPTR)fn, (STRPTR)"d");
    for (i = 0; i < 3; i++) {
        f = Open((STRPTR)fn, MODE_NEWFILE);
        Close(f);
    }
    got("NRF_WAIT_REPLY, three changes");
    got("after the reply");
    EndNotify(&fr);
    got("end");
    DeleteFile((STRPTR)fn);
    DeleteFile((STRPTR)dn);
}

int main(void)
{
    BYTE sig;
    BPTR f;

    ((struct Process *)FindTask(NULL))->pr_WindowPtr = (APTR)-1;
    port = CreateMsgPort();
    run("RAM:");
    path(fn, "probe-ns");

    /* by signal */
    sig = AllocSignal(-1);
    fr.nr_Name = (STRPTR)"RAM:probe-ns";
    fr.nr_FullName = NULL;
    fr.nr_Flags = NRF_SEND_SIGNAL;
    fr.nr_stuff.nr_Signal.nr_Task = FindTask(NULL);
    fr.nr_stuff.nr_Signal.nr_SignalNum = sig;
    SetSignal(0, 1UL << sig);
    ok("StartNotify by signal", StartNotify(&fr));
    f = Open((STRPTR)"RAM:probe-ns", MODE_NEWFILE);
    Close(f);
    Delay(10);
    probe_s("signalled ");
    probe_dec((SetSignal(0, 0) & (1UL << sig)) != 0);
    probe_ch('\n');
    EndNotify(&fr);
    DeleteFile((STRPTR)"RAM:probe-ns");
    FreeSignal(sig);

    fr.nr_Name = (STRPTR)"NoSuchVolume:x";
    fr.nr_FullName = NULL;
    fr.nr_Flags = NRF_SEND_MESSAGE;
    fr.nr_stuff.nr_Msg.nr_Port = port;
    ok("on a missing volume", StartNotify(&fr));
    fr.nr_Name = (STRPTR)"RAM:nodir/x";
    fr.nr_FullName = NULL;
    ok("in a missing directory", StartNotify(&fr));
    if (fr.nr_Handler)
        EndNotify(&fr);

    f = Lock((STRPTR)"FFS:", SHARED_LOCK);
    if (!f)
        probe_s("no volume FFS:\n");
    else {
        UnLock(f);
        run("FFS:");
    }
    DeleteMsgPort(port);
    return 0;
}
