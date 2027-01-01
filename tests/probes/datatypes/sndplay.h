/* sndplay.h - records what a sound object asks of audio.device (Phase 253) */
#include "snd.h"
#include <devices/audio.h>
#include <dos/dosextens.h>

static struct Rec { UWORD cmd; UBYTE flags, unit, data[4]; BYTE pri; ULONG len; UWORD per, vol, cyc; char task[24]; BYTE abort; } recs[64];
static volatile int nrec;
APTR oldbegin, oldabort;
static struct IOAudio aio;
static UBYTE *watch;            /* the sample: is it played from there? */
static UBYTE inplace[64];
static BYTE sig;

void logit(struct IOAudio *io, LONG abort)
{
    struct Rec *r = &recs[nrec];
    const char *n = (const char *)FindTask(NULL)->tc_Node.ln_Name;
    int i;
    if (nrec >= 64) return;
    r->cmd = io->ioa_Request.io_Command; r->flags = io->ioa_Request.io_Flags; r->unit = (ULONG)io->ioa_Request.io_Unit; r->pri = io->ioa_Request.io_Message.mn_Node.ln_Pri;
    r->len = io->ioa_Length; r->per = io->ioa_Period; r->vol = io->ioa_Volume; r->cyc = io->ioa_Cycles; r->abort = abort;
    for (i = 0; i < 4; i++) r->data[i] = (io->ioa_Data && io->ioa_Length >= 4) ? io->ioa_Data[i] : 0;
    inplace[nrec] = io->ioa_Data == watch;
    for (i = 0; n && n[i] && i < 23; i++) r->task[i] = n[i];
    r->task[i] = 0;
    nrec++;
}
extern void newbegin(void), newabort(void);
__asm(" .text\n .even\n .globl _newbegin\n_newbegin: movem.l d0-d7/a0-a6,-(sp)\n clr.l -(sp)\n move.l a1,-(sp)\n jsr _logit\n addq.l #8,sp\n movem.l (sp)+,d0-d7/a0-a6\n move.l _oldbegin,-(sp)\n rts\n"
      " .globl _newabort\n_newabort: movem.l d0-d7/a0-a6,-(sp)\n pea 1\n move.l a1,-(sp)\n jsr _logit\n addq.l #8,sp\n movem.l (sp)+,d0-d7/a0-a6\n move.l _oldabort,-(sp)\n rts\n");

static int record_on(void)
{
    aio.ioa_Request.io_Message.mn_ReplyPort = CreateMsgPort();
    aio.ioa_Length = 0;
    if (OpenDevice((STRPTR)"audio.device", 0, (struct IORequest *)&aio, 0)) { probe_s("no audio.device\n"); return 0; }
    oldbegin = SetFunction((struct Library *)aio.ioa_Request.io_Device, -30, (APTR)newbegin);
    oldabort = SetFunction((struct Library *)aio.ioa_Request.io_Device, -36, (APTR)newabort);
    sig = AllocSignal(-1);
    return 1;
}
static void record_off(void)
{
    SetFunction((struct Library *)aio.ioa_Request.io_Device, -30, oldbegin);
    SetFunction((struct Library *)aio.ioa_Request.io_Device, -36, oldabort);
    CloseDevice((struct IORequest *)&aio);
}

static void show(const char *what)
{
    static const char *n[] = { "invalid", "reset", "read", "write", "update", "clear", "stop", "start", "flush", "free", "setprec", "finish", "pervol", "lock", "waitcycle" };
    int i, k = nrec;
    BOOL s = (SetSignal(0, 1L << sig) & (1L << sig)) != 0;
    probe_s(what); probe_s(s ? ": signal\n" : ": no signal\n");
    for (i = 0; i < k; i++)
    {
        struct Rec *r = &recs[i];
        probe_s("  "); if (r->abort) probe_s("ABORT ");
        if (r->cmd == ADCMD_ALLOCATE) probe_s("allocate"); else if (r->cmd < 15) probe_s(n[r->cmd]); else probe_dec(r->cmd);
        probe_s(" flags "); probe_hex(r->flags, 2); probe_s(" unit "); probe_dec(r->unit); probe_s(" pri "); probe_dec(r->pri);
        if (r->cmd == CMD_WRITE || r->cmd == ADCMD_PERVOL || r->cmd == ADCMD_ALLOCATE)
        {
            probe_s(" len "); probe_dec(r->len); probe_s(" per "); probe_dec(r->per); probe_s(" vol "); probe_dec(r->vol); probe_s(" cyc "); probe_dec(r->cyc);
            probe_s(" data"); { int j; for (j = 0; j < 4; j++) { probe_ch(' '); probe_hex(r->data[j], 2); } }
            if (inplace[i]) probe_s(" (the sample)");
        }
        probe_s(" by "); probe_s(r->task); probe_ch('\n');
    }
    nrec = 0;
}

static UBYTE *ramp(LONG n, ULONG mem, int step)
{
    UBYTE *p = AllocVec(n + 4, mem);
    LONG i;
    for (i = 0; p && i < n; i++) p[i] = i * step;
    return p;
}

static Object *snd(UBYTE *s, LONG n, ULONG per, ULONG vol, ULONG cyc, ULONG t1, ULONG d1)
{
    static struct TagItem t[10];
    watch = s;
    t[0].ti_Tag = SDTA_Sample; t[0].ti_Data = (ULONG)s; t[1].ti_Tag = SDTA_SampleLength; t[1].ti_Data = n; t[2].ti_Tag = SDTA_Period; t[2].ti_Data = per;
    t[3].ti_Tag = SDTA_Volume; t[3].ti_Data = vol; t[4].ti_Tag = SDTA_Cycles; t[4].ti_Data = cyc; t[5].ti_Tag = SDTA_SignalTask; t[5].ti_Data = (ULONG)FindTask(NULL);
    t[6].ti_Tag = SDTA_SignalBit; t[6].ti_Data = 1L << sig; t[7].ti_Tag = t1; t[7].ti_Data = d1; t[8].ti_Tag = TAG_DONE;
    return ram(t);
}
