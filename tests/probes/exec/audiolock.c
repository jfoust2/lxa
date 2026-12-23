/*
 * Probe: audio.device ADCMD_LOCK.  A lock stays pending while the channel
 * is ours; what happens to it (and to the thief) when a higher-precedence
 * allocation wants the channel, when the owner frees the channel, and with
 * a wrong key.  Fish SendMorse locks its channel and treats a completed
 * lock as "A channel was stolen!"; lxa completed every ADCMD_LOCK at once
 * (IOERR_NOCMD).
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <devices/audio.h>
#include <dos/dos.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/alib_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static UBYTE ch0[] = { 1 };

static void state(const char *label, struct IOAudio *io)
{
    probe_s(label);
    if (!CheckIO((struct IORequest *)io))
        probe_s(" = pending\n");
    else
    {
        WaitIO((struct IORequest *)io);
        probe_s(" = done, io_Error ");
        probe_dec(io->ioa_Request.io_Error);
        probe_s(", unit ");
        probe_dec((LONG)(ULONG)io->ioa_Request.io_Unit);
        probe_ch('\n');
    }
}

static void alloc_req(struct IOAudio *io, BYTE pri, UBYTE flags)
{
    io->ioa_Request.io_Message.mn_Node.ln_Pri = pri;
    io->ioa_Request.io_Command = ADCMD_ALLOCATE;
    io->ioa_Request.io_Flags = flags;
    io->ioa_AllocKey = 0;
    io->ioa_Data = ch0;
    io->ioa_Length = sizeof(ch0);
}

static void lock_req(struct IOAudio *lk, struct IOAudio *owner)
{
    *lk = *owner;
    lk->ioa_Request.io_Message.mn_ReplyPort = lk->ioa_Request.io_Message.mn_ReplyPort;
    lk->ioa_Request.io_Command = ADCMD_LOCK;
    lk->ioa_Request.io_Flags = 0;
}

static void free_req(struct IOAudio *owner)
{
    owner->ioa_Request.io_Command = ADCMD_FREE;
    owner->ioa_Request.io_Flags = IOF_QUICK;
    BeginIO((struct IORequest *)owner);
    WaitIO((struct IORequest *)owner);
}

int main(void)
{
    struct MsgPort *p1 = CreateMsgPort(), *p2 = CreateMsgPort(), *p3 = CreateMsgPort();
    struct IOAudio *own = (struct IOAudio *)CreateIORequest(p1, sizeof(struct IOAudio));
    struct IOAudio *lk = (struct IOAudio *)CreateIORequest(p2, sizeof(struct IOAudio));
    struct IOAudio *thief = (struct IOAudio *)CreateIORequest(p3, sizeof(struct IOAudio));
    LONG err;

    if (!p1 || !p2 || !p3 || !own || !lk || !thief)
        return 20;

    own->ioa_Length = 0;
    err = OpenDevice((STRPTR)"audio.device", 0, (struct IORequest *)own, 0);
    P_LONG("OpenDevice", err);
    if (err)
        return 20;
    *thief = *own;
    thief->ioa_Request.io_Message.mn_ReplyPort = p3;

    P_SECTION("lock, then FREE by the owner");
    alloc_req(own, 0, ADIOF_NOWAIT | IOF_QUICK);
    BeginIO((struct IORequest *)own);
    WaitIO((struct IORequest *)own);
    P_LONG("allocate io_Error", own->ioa_Request.io_Error);
    P_LONG("allocate unit", (LONG)(ULONG)own->ioa_Request.io_Unit);
    lock_req(lk, own);
    lk->ioa_Request.io_Message.mn_ReplyPort = p2;
    BeginIO((struct IORequest *)lk);
    Delay(5);
    state("lock after 5 ticks", lk);
    free_req(own);
    P_LONG("free io_Error", own->ioa_Request.io_Error);
    Delay(2);
    state("lock after FREE", lk);

    P_SECTION("lock, then a higher-precedence NOWAIT allocation");
    alloc_req(own, 0, ADIOF_NOWAIT | IOF_QUICK);
    BeginIO((struct IORequest *)own);
    WaitIO((struct IORequest *)own);
    lock_req(lk, own);
    lk->ioa_Request.io_Message.mn_ReplyPort = p2;
    BeginIO((struct IORequest *)lk);
    alloc_req(thief, 10, ADIOF_NOWAIT);
    BeginIO((struct IORequest *)thief);
    Delay(2);
    state("thief", thief);
    state("lock", lk);
    free_req(own);
    P_LONG("owner free io_Error", own->ioa_Request.io_Error);
    if (thief->ioa_Request.io_Error == 0 && thief->ioa_Request.io_Unit)
        free_req(thief);

    P_SECTION("lock, then a higher-precedence waiting allocation");
    alloc_req(own, 0, ADIOF_NOWAIT | IOF_QUICK);
    BeginIO((struct IORequest *)own);
    WaitIO((struct IORequest *)own);
    lock_req(lk, own);
    lk->ioa_Request.io_Message.mn_ReplyPort = p2;
    BeginIO((struct IORequest *)lk);
    alloc_req(thief, 10, 0);
    BeginIO((struct IORequest *)thief);
    Delay(2);
    state("thief", thief);
    state("lock", lk);
    free_req(own);
    P_LONG("owner free io_Error", own->ioa_Request.io_Error);
    Delay(2);
    state("thief after the owner's FREE", thief);
    if (CheckIO((struct IORequest *)thief) && thief->ioa_Request.io_Error == 0)
        free_req(thief);
    else
    {
        AbortIO((struct IORequest *)thief);
        WaitIO((struct IORequest *)thief);
    }

    P_SECTION("lock, then a lower-precedence NOWAIT allocation");
    alloc_req(own, 0, ADIOF_NOWAIT | IOF_QUICK);
    BeginIO((struct IORequest *)own);
    WaitIO((struct IORequest *)own);
    lock_req(lk, own);
    lk->ioa_Request.io_Message.mn_ReplyPort = p2;
    BeginIO((struct IORequest *)lk);
    alloc_req(thief, -10, ADIOF_NOWAIT);
    BeginIO((struct IORequest *)thief);
    Delay(2);
    state("thief", thief);
    state("lock", lk);
    free_req(own);
    Delay(2);
    state("lock after FREE", lk);

    P_SECTION("lock with a wrong key");
    alloc_req(own, 0, ADIOF_NOWAIT | IOF_QUICK);
    BeginIO((struct IORequest *)own);
    WaitIO((struct IORequest *)own);
    lock_req(lk, own);
    lk->ioa_Request.io_Message.mn_ReplyPort = p2;
    lk->ioa_AllocKey = own->ioa_AllocKey + 1;
    BeginIO((struct IORequest *)lk);
    Delay(2);
    state("lock", lk);
    if (!CheckIO((struct IORequest *)lk))
    {
        AbortIO((struct IORequest *)lk);
        WaitIO((struct IORequest *)lk);
    }
    free_req(own);

    CloseDevice((struct IORequest *)own);
    return 0;
}
