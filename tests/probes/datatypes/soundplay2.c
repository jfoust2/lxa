/*
 * Probe (Phase 253): sounds in fast memory, short, odd and long ones,
 * the other triggers, and no free channel.  Streams are left out: 3.1 plays
 * uninitialised memory first and never asks for the next buffer.
 * rdd: time 150
 */
#include "sndplay.h"

int main(void)
{
    Object *o;
    int i;
    if (!dt_open() || !record_on()) return 0;
    P_SECTION("memory");
    o = snd(ramp(1000, MEMF_FAST, 3), 1000, 400, 64, 1, TAG_IGNORE, 0); trig(o, NULL, STM_PLAY); Delay(50); show("fast memory"); DisposeDTObject(o); show("disposed");
    o = snd(ramp(31, MEMF_CHIP, 3), 31, 400, 64, 1, TAG_IGNORE, 0); trig(o, NULL, STM_PLAY); Delay(30); show("31 bytes"); DisposeDTObject(o); show("disposed");
    o = snd(ramp(2, MEMF_CHIP, 3), 2, 400, 64, 1, TAG_IGNORE, 0); trig(o, NULL, STM_PLAY); Delay(30); show("2 bytes"); DisposeDTObject(o); show("disposed");
    o = snd(ramp(1000, MEMF_FAST, 3), 1000, 400, 64, 3, TAG_IGNORE, 0); trig(o, NULL, STM_PLAY); Delay(100); show("fast memory, three times"); DisposeDTObject(o); show("disposed");
    o = snd(ramp(9000, MEMF_FAST, 3), 9000, 400, 64, 2, TAG_IGNORE, 0); trig(o, NULL, STM_PLAY); Delay(150); show("fast memory, 9000 bytes twice"); DisposeDTObject(o); show("disposed");
    P_SECTION("nothing to play");
    o = ram(NULL); P_LONG("play", trig(o, NULL, STM_PLAY)); Delay(30); show("no sample"); DisposeDTObject(o); show("disposed");
    P_SECTION("long");
    o = snd(ramp(140000, MEMF_CHIP, 3), 140000, 124, 64, 2, TAG_IGNORE, 0); trig(o, NULL, STM_PLAY); Delay(300); show("140000 bytes"); DisposeDTObject(o); show("disposed");
    o = snd(ramp(140000, MEMF_FAST, 3), 140000, 124, 64, 2, TAG_IGNORE, 0); trig(o, NULL, STM_PLAY); Delay(300); show("fast memory, twice"); DisposeDTObject(o); show("disposed");
    P_SECTION("other triggers");
    o = snd(ramp(8000, MEMF_CHIP, 3), 8000, 400, 64, 1, TAG_IGNORE, 0);
    for (i = 0; i < 24; i += i < 3 ? 1 : 5)
        if (i != STM_PLAY)
        {
            trig(o, NULL, STM_PLAY); Delay(5); nrec = 0;
            probe_s("trigger "); probe_dec(i); probe_s(" = "); probe_dec(trig(o, NULL, i)); probe_ch('\n');
            Delay(5); if (nrec) show("asked"); Delay(70); SetSignal(0, 1L << sig); nrec = 0;
        }
    DisposeDTObject(o);
    P_SECTION("no free channel");
    {
        struct IOAudio *a = AllocMem(sizeof(*a), MEMF_PUBLIC | MEMF_CLEAR);
        static UBYTE all[] = { 15 };
        *a = aio; a->ioa_Request.io_Command = ADCMD_ALLOCATE; a->ioa_Request.io_Flags = ADIOF_NOWAIT | IOF_QUICK; a->ioa_Request.io_Message.mn_Node.ln_Pri = 127; a->ioa_Data = all; a->ioa_Length = 1;
        BeginIO((struct IORequest *)a); WaitIO((struct IORequest *)a); nrec = 0;
        o = snd(ramp(1000, MEMF_CHIP, 3), 1000, 400, 64, 1, TAG_IGNORE, 0); P_LONG("play", trig(o, NULL, STM_PLAY)); Delay(30); show("taken");
        a->ioa_Request.io_Command = ADCMD_FREE; a->ioa_Request.io_Flags = IOF_QUICK; BeginIO((struct IORequest *)a); WaitIO((struct IORequest *)a); nrec = 0; Delay(30); show("free again");
        trig(o, NULL, STM_PLAY); Delay(30); show("play"); DisposeDTObject(o); Delay(10); show("disposed");
    }
    record_off(); dt_close();
    return 0;
}
