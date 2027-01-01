/*
 * Probe (Phase 253): CMD_WRITE of odd, short and very long samples - the
 * error, the unit afterwards and whether it takes the time of the sound.
 * rdd: time 60
 */
#include <exec/memory.h>
#include <devices/audio.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "../probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static void begin(struct IOAudio *io)
{
    register struct IOAudio *a1 __asm("a1") = io;
    register struct Device  *a6 __asm("a6") = io->ioa_Request.io_Device;
    __asm volatile ("jsr a6@(-30:W)" : "+r" (a1) : "r" (a6) : "d0", "d1", "a0", "cc", "memory");
}

static ULONG ticks(void) { struct DateStamp d; DateStamp(&d); return d.ds_Minute * 3000 + d.ds_Tick; }

int main(void)
{
    static const ULONG len[] = { 8000, 8001, 31, 3, 2, 1, 0, 131072, 131073, 131074 };
    static UBYTE map[] = { 1, 2, 4, 8 };
    struct MsgPort *p = CreateMsgPort();
    struct IOAudio *a = (struct IOAudio *)CreateIORequest(p, sizeof(*a)), *w = (struct IOAudio *)CreateIORequest(p, sizeof(*w));
    UBYTE *s = AllocMem(131080, MEMF_CHIP | MEMF_CLEAR);
    int i;

    a->ioa_Data = map; a->ioa_Length = 4;
    P_LONG("open", OpenDevice((STRPTR)"audio.device", 0, (struct IORequest *)a, 0)); P_LONG("unit", (ULONG)a->ioa_Request.io_Unit);
    for (i = 0; i < 10; i++)
    {
        ULONG t = ticks();
        *w = *a;
        w->ioa_Request.io_Command = CMD_WRITE; w->ioa_Request.io_Flags = ADIOF_PERVOL; w->ioa_Data = s; w->ioa_Length = len[i]; w->ioa_Period = len[i] > 10000 ? 124 : 400; w->ioa_Volume = 0; w->ioa_Cycles = 1;
        begin(w); WaitIO((struct IORequest *)w); t = ticks() - t;
        probe_dec(len[i]); probe_s(": error "); probe_dec(w->ioa_Request.io_Error); probe_s(" unit "); probe_dec((ULONG)w->ioa_Request.io_Unit);
        probe_s(" length "); probe_dec(w->ioa_Length); probe_s(t > 200 ? " long\n" : t > 30 ? " a second\n" : " at once\n");
    }
    CloseDevice((struct IORequest *)a);
    return 0;
}
