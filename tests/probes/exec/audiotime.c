/*
 * Probe: how long audio.device plays a CMD_WRITE.  One cycle is ioa_Length
 * samples of ioa_Period colour clocks each (3546895 Hz on PAL): 800 samples
 * at period 500 are about 0.113 s, 20 cycles about 2.26 s.  VideoScape 3D
 * loops a very short sound (ioa_Cycles 0) while it renders: lxa took one
 * cycle for 1 microsecond and its VBlank hook never caught up, so no task
 * ran again.  The probe plays such a sound, checks that Delay() still
 * returns, and aborts it.  Durations are printed as ranges (probe rule: no
 * raw timing).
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

static LONG ticks_now(void)
{
    struct DateStamp ds;
    DateStamp(&ds);
    return ds.ds_Minute * 3000 + ds.ds_Tick;
}

int main(void)
{
    static UBYTE map[] = { 1 };
    BYTE *wave = AllocMem(800, MEMF_CHIP | MEMF_CLEAR);
    struct MsgPort *port = CreateMsgPort();
    struct IOAudio *io = (struct IOAudio *)CreateIORequest(port, sizeof(struct IOAudio));
    struct IOAudio *io2 = (struct IOAudio *)CreateIORequest(port, sizeof(struct IOAudio));
    LONG t0, t, err;

    if (!wave || !port || !io || !io2)
        return 20;

    io->ioa_Request.io_Message.mn_Node.ln_Pri = 0;
    io->ioa_Data = map;
    io->ioa_Length = sizeof(map);
    err = OpenDevice((STRPTR)"audio.device", 0, (struct IORequest *)io, 0);
    P_LONG("OpenDevice", err);
    if (err)
        return 20;

    P_SECTION("800 samples, period 500, 20 cycles");
    io->ioa_Request.io_Command = CMD_WRITE;
    io->ioa_Request.io_Flags = ADIOF_PERVOL;
    io->ioa_Data = (UBYTE *)wave;
    io->ioa_Length = 800;
    io->ioa_Period = 500;
    io->ioa_Volume = 0;
    io->ioa_Cycles = 20;
    t0 = ticks_now();
    BeginIO((struct IORequest *)io);
    WaitIO((struct IORequest *)io);
    t = ticks_now() - t0;
    P_LONG("io_Error", io->ioa_Request.io_Error);
    P_BOOL("took 2.0 to 2.6 s", t >= 100 && t <= 130);

    P_SECTION("2 samples, period 124, cycles 0 (forever)");
    io->ioa_Request.io_Command = CMD_WRITE;
    io->ioa_Request.io_Flags = ADIOF_PERVOL;
    io->ioa_Data = (UBYTE *)wave;
    io->ioa_Length = 2;
    io->ioa_Period = 124;
    io->ioa_Volume = 0;
    io->ioa_Cycles = 0;
    BeginIO((struct IORequest *)io);
    /* a second write queued behind the playing one */
    *io2 = *io;
    io2->ioa_Request.io_Message.mn_ReplyPort = port;
    io2->ioa_Length = 800;
    io2->ioa_Cycles = 1;
    BeginIO((struct IORequest *)io2);
    t0 = ticks_now();
    Delay(25);
    t = ticks_now() - t0;
    P_BOOL("Delay(25) returned after 0.4 to 1 s", t >= 20 && t <= 50);
    P_BOOL("still playing", CheckIO((struct IORequest *)io) == NULL);
    P_BOOL("queued write waiting", CheckIO((struct IORequest *)io2) == NULL);
    AbortIO((struct IORequest *)io2);
    WaitIO((struct IORequest *)io2);
    P_LONG("queued write: io_Error after AbortIO", io2->ioa_Request.io_Error);
    P_BOOL("still playing after aborting the queued write", CheckIO((struct IORequest *)io) == NULL);
    AbortIO((struct IORequest *)io);
    WaitIO((struct IORequest *)io);
    P_LONG("playing write: io_Error after AbortIO", io->ioa_Request.io_Error);

    CloseDevice((struct IORequest *)io);
    DeleteIORequest((struct IORequest *)io2);
    DeleteIORequest((struct IORequest *)io);
    DeleteMsgPort(port);
    FreeMem(wave, 800);
    return 0;
}
