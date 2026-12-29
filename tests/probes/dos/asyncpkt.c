/*
 * Probe: SendPkt() with WaitPkt() and with a reply port of the program's,
 * UnGetC() with EOF, MatchFirst()/MatchNext() inside directories
 * (an_Current->an_Lock), names relative to a directory reached through an
 * assign, and timer.device commands.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/errors.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dosasl.h>
#include <dos/stdio.h>
#include <devices/timer.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static void n(LONG v) { probe_ch(' '); probe_dec(v); }

static void packets(void)
{
    struct DosPacket *dp = AllocDosObject(DOS_STDPKT, NULL), *got;
    struct Process *me = (struct Process *)FindTask(NULL);
    struct MsgPort *mp = CreateMsgPort();
    BPTR l = Lock((STRPTR)"RAM:", SHARED_LOCK);
    struct MsgPort *fs = ((struct FileLock *)BADDR(l))->fl_Task;

    dp->dp_Type = ACTION_IS_FILESYSTEM;
    SendPkt(dp, fs, &me->pr_MsgPort);
    got = WaitPkt();
    probe_s("WaitPkt:"); n(got == dp); n(dp->dp_Res1);
    n(dp->dp_Port == fs); n(dp->dp_Port == &me->pr_MsgPort);
    probe_ch('\n');
    dp->dp_Type = 4711;
    SendPkt(dp, fs, mp);
    WaitPort(mp);
    probe_s("own port:"); n(GetMsg(mp) == dp->dp_Link); n(dp->dp_Res1); n(dp->dp_Res2);
    n(dp->dp_Link->mn_Node.ln_Name == (char *)dp);
    probe_ch('\n');
    UnLock(l);
    DeleteMsgPort(mp);
    FreeDosObject(DOS_STDPKT, dp);
}

static void ungetc(void)
{
    BPTR f = Open((STRPTR)"T:ap-u", MODE_NEWFILE);

    Write(f, (APTR)"abc", 3);
    Close(f);
    f = Open((STRPTR)"T:ap-u", MODE_OLDFILE);
    probe_s("UnGetC:");
    n(FGetC(f)); n(UnGetC(f, -1)); n(FGetC(f)); n(UnGetC(f, 'x')); n(FGetC(f)); n(FGetC(f)); n(FGetC(f));
    n(FGetC(f)); n(UnGetC(f, -1)); n(FGetC(f)); n(FGetC(f));
    probe_ch('\n');
    Close(f);
    DeleteFile((STRPTR)"T:ap-u");
}

static void match(void)
{
    struct AnchorPath *ap = AllocVec(sizeof *ap + 128, MEMF_CLEAR);
    BPTR l, f, old;
    LONG e;
    char nm[64];

    UnLock(CreateDir((STRPTR)"T:ap-d"));
    UnLock(CreateDir((STRPTR)"T:ap-d/one"));
    f = Open((STRPTR)"T:ap-d/one/file", MODE_NEWFILE);
    Close(f);
    ap->ap_Strlen = 128;
    ap->ap_BreakBits = 0;
    for (e = MatchFirst((STRPTR)"T:ap-d/#?", ap); !e; e = MatchNext(ap)) {
        probe_s("match: "); probe_s(ap->ap_Info.fib_FileName);
        probe_ch(' '); probe_s(ap->ap_Buf);
        n(ap->ap_Flags);
        nm[0] = 0;
        NameFromLock(ap->ap_Current->an_Lock, (STRPTR)nm, 64);
        probe_ch(' '); probe_s(nm);
        probe_ch('\n');
        if (ap->ap_Info.fib_DirEntryType > 0 && !(ap->ap_Flags & APF_DIDDIR))
            ap->ap_Flags |= APF_DODIR;
        ap->ap_Flags &= ~APF_DIDDIR;
    }
    probe_s("end:"); n(e); probe_ch('\n');
    MatchEnd(ap);
    FreeVec(ap);

    AssignPath((STRPTR)"APX", (STRPTR)"T:ap-d");
    l = Lock((STRPTR)"APX:one", SHARED_LOCK);
    probe_s("through an AssignPath:"); n(l != 0);
    if (l) {
        old = CurrentDir(l);
        f = Open((STRPTR)"file", MODE_OLDFILE); n(f != 0); if (f) Close(f);
        f = Lock((STRPTR)"/", SHARED_LOCK); nm[0] = 0; NameFromLock(f, (STRPTR)nm, 64); probe_ch(' '); probe_s(nm); UnLock(f);
        f = Lock((STRPTR)"//one", SHARED_LOCK); n(f != 0); if (f) UnLock(f);
        CurrentDir(old);
        UnLock(l);
    }
    probe_ch('\n');
    n(AssignLock((STRPTR)"APX", 0)); probe_ch('\n');
    DeleteFile((STRPTR)"T:ap-d/one/file");
    DeleteFile((STRPTR)"T:ap-d/one");
    DeleteFile((STRPTR)"T:ap-d");
}

static void timer(void)
{
    static const UWORD cmd[] = { CMD_INVALID, CMD_RESET, CMD_READ, CMD_WRITE, CMD_UPDATE, CMD_CLEAR, CMD_STOP, CMD_START, CMD_FLUSH, TR_GETSYSTIME, 12, 99 };
    struct MsgPort *mp = CreateMsgPort();
    struct timerequest *t = CreateIORequest(mp, sizeof *t);
    struct timeval was, now;
    int i;

    probe_s("OpenDevice units:");
    for (i = 0; i < 7; i++) {
        LONG e = OpenDevice((STRPTR)"timer.device", i, (struct IORequest *)t, 0);

        n(e);
        if (!e) CloseDevice((struct IORequest *)t);
    }
    probe_ch('\n');
    OpenDevice((STRPTR)"timer.device", UNIT_VBLANK, (struct IORequest *)t, 0);
    probe_s("commands:");
    for (i = 0; i < 12; i++) {
        t->tr_node.io_Command = cmd[i];
        t->tr_time.tv_secs = 0;
        t->tr_time.tv_micro = 1;
        n(DoIO((struct IORequest *)t));
    }
    probe_ch('\n');
    t->tr_node.io_Command = TR_GETSYSTIME;
    DoIO((struct IORequest *)t); was = t->tr_time;
    t->tr_node.io_Command = TR_SETSYSTIME;
    t->tr_time.tv_secs = 500000000; t->tr_time.tv_micro = 0;
    probe_s("TR_SETSYSTIME:"); n(DoIO((struct IORequest *)t));
    t->tr_node.io_Command = TR_GETSYSTIME;
    DoIO((struct IORequest *)t); now = t->tr_time;
    n(now.tv_secs >= 500000000 && now.tv_secs < 500000003);
    t->tr_node.io_Command = TR_SETSYSTIME;
    t->tr_time = was;
    DoIO((struct IORequest *)t);
    t->tr_node.io_Command = TR_ADDREQUEST;
    t->tr_time.tv_secs = 0; t->tr_time.tv_micro = 0;
    n(DoIO((struct IORequest *)t));
    n(t->tr_time.tv_secs); n(t->tr_time.tv_micro);
    probe_ch('\n');
    t->tr_node.io_Command = TR_ADDREQUEST;
    t->tr_time.tv_secs = 100; t->tr_time.tv_micro = 0;
    SendIO((struct IORequest *)t);
    probe_s("AbortIO:"); n(CheckIO((struct IORequest *)t) != 0); AbortIO((struct IORequest *)t); n(WaitIO((struct IORequest *)t)); AbortIO((struct IORequest *)t); n(t->tr_node.io_Error);
    probe_ch('\n');
    CloseDevice((struct IORequest *)t);
    DeleteIORequest(t);
    DeleteMsgPort(mp);
}

int main(void)
{
    ((struct Process *)FindTask(NULL))->pr_WindowPtr = (APTR)-1;
    packets();
    ungetc();
    match();
    timer();
    return 0;
}
