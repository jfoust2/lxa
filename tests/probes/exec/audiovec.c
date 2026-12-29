/*
 * Probe: the audio interrupts.  Players that use the sound registers put a
 * handler into the vectors AUD0-AUD3 (SetIntVector) and refill or repeat
 * their buffers from it.  Checks what exec gives such a handler, in which
 * order it serves the four channels, Disable(), Signal() and Cause() from
 * the handler, and how often a playing channel interrupts: 100 words at
 * period 500 last 100000 colour clocks, so half a second has about 17.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/interrupts.h>
#include <exec/tasks.h>
#include <hardware/custom.h>
#include <hardware/dmabits.h>
#include <hardware/intbits.h>
#include <dos/dos.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

#define CUSTOM ((volatile struct Custom *)0xdff000)
#define AUDBITS (INTF_AUD0 | INTF_AUD1 | INTF_AUD2 | INTF_AUD3)

struct Rec
{
    ULONG d1, a0, a1, a5, a6, sr;       /* 0..20 */
    UWORD bit;                          /* 24: this channel's INTREQ bit */
    UWORD count;                        /* 26 */
    ULONG code;                         /* 28 */
};

struct Rec rec[4];
UBYTE order[16];
volatile LONG norder;
struct Task *me;
ULONG sigmask;
volatile LONG soft, softseen, wakes;
struct Interrupt softint;

/* stores what it was given, acknowledges, and goes on in C */
void handler(void);
__asm(
"       .text\n"
"       .globl  _handler\n"
"_handler:\n"
"       movem.l d2/a2,-(sp)\n"
"       move.l  d1,(a1)\n"
"       move.l  a0,4(a1)\n"
"       move.l  a1,8(a1)\n"
"       move.l  a5,12(a1)\n"
"       move.l  a6,16(a1)\n"
"       move.w  sr,22(a1)\n"
"       move.w  24(a1),0xdff09c\n"
"       addq.w  #1,26(a1)\n"
"       move.l  a1,-(sp)\n"
"       jsr     _handler_c\n"
"       addq.l  #4,sp\n"
"       movem.l (sp)+,d2/a2\n"
"       rts\n"
);
void softcode(void);
__asm(
"       .globl  _softcode\n"
"_softcode:\n"
"       addq.l  #1,_soft\n"
"       rts\n"
);

void handler_c(struct Rec *r)
{
    if (norder < 16)
        order[norder++] = (UBYTE)(r - rec);
    if (sigmask)
        Signal(me, sigmask);
    if (softint.is_Code)
    {
        LONG before = soft;
        Cause(&softint);
        softseen += soft - before;      /* did it run at once? */
    }
}

static void show_order(const char *what)
{
    LONG i;
    P_SECTION(what);
    for (i = 0; i < norder; i++)
        P_LONG(" channel", order[i]);
    norder = 0;
}

int main(void)
{
    UBYTE *sample = AllocMem(200, MEMF_CHIP | MEMF_CLEAR);
    struct Interrupt irq[4], *old[4];
    LONG i, n, sig = AllocSignal(-1);
    UWORD intena = CUSTOM->intenar;

    if (!sample || sig < 0)
        return 20;
    me = FindTask(NULL);
    CUSTOM->intena = AUDBITS;
    CUSTOM->intreq = AUDBITS;
    for (i = 0; i < 4; i++)
    {
        rec[i].bit = INTF_AUD0 << i;
        irq[i].is_Node.ln_Type = NT_INTERRUPT;
        irq[i].is_Node.ln_Pri = 0;
        irq[i].is_Node.ln_Name = (char *)"audiovec";
        irq[i].is_Data = &rec[i];
        irq[i].is_Code = handler;
        old[i] = SetIntVector(INTB_AUD0 + i, &irq[i]);
    }

    P_SECTION("requested by software");
    CUSTOM->intena = INTF_SETCLR | AUDBITS;
    CUSTOM->intreq = INTF_SETCLR | INTF_AUD1;
    for (n = 0; n < 1000 && !norder; n++)
        ;
    show_order("one");
    P_HEX("D1", rec[1].d1);
    P_HEX("A0", rec[1].a0);
    P_LONG("A1 is_Data", rec[1].a1 == (ULONG)&rec[1]);
    P_LONG("A5 is_Code", rec[1].a5 == (ULONG)handler);
    P_LONG("A6 ExecBase", rec[1].a6 == (ULONG)SysBase);
    P_HEX("SR", rec[1].sr & 0x2700);
    P_LONG("served once", rec[1].count);

    P_SECTION("all four at once");
    CUSTOM->intena = AUDBITS;
    CUSTOM->intreq = INTF_SETCLR | AUDBITS;
    P_LONG("while not enabled", norder);
    CUSTOM->intena = INTF_SETCLR | AUDBITS;
    for (n = 0; n < 1000 && norder < 4; n++)
        ;
    show_order("order");
    P_HEX("D1 of channel 0", rec[0].d1);
    P_HEX("D1 of channel 1", rec[1].d1);
    P_HEX("D1 of channel 2", rec[2].d1);
    P_HEX("D1 of channel 3", rec[3].d1);

    P_SECTION("Disable()");
    Disable();
    CUSTOM->intreq = INTF_SETCLR | INTF_AUD2;
    for (n = 0; n < 1000; n++)
        ;
    i = norder;
    Enable();
    for (n = 0; n < 1000 && !norder; n++)
        ;
    P_LONG("disabled", i);
    show_order("enabled");

    P_SECTION("Signal() and Cause()");
    softint.is_Node.ln_Type = NT_INTERRUPT;
    softint.is_Node.ln_Pri = 0;
    softint.is_Node.ln_Name = (char *)"audiovec soft";
    softint.is_Code = softcode;
    sigmask = 1UL << sig;
    CUSTOM->intreq = INTF_SETCLR | INTF_AUD3;
    P_LONG("signal came", Wait(sigmask | SIGBREAKF_CTRL_C) == sigmask);
    P_LONG("soft interrupts", soft);
    P_LONG("inside the handler", softseen);
    norder = 0;
    softint.is_Code = NULL;

    P_SECTION("a playing channel");
    CUSTOM->dmacon = DMAF_AUD0;
    CUSTOM->aud[0].ac_ptr = (UWORD *)sample;
    CUSTOM->aud[0].ac_len = 100;
    CUSTOM->aud[0].ac_per = 500;
    CUSTOM->aud[0].ac_vol = 0;
    rec[0].count = 0;
    CUSTOM->dmacon = DMAF_SETCLR | DMAF_MASTER | DMAF_AUD0;
    Delay(25);
    n = rec[0].count;
    P_LONG("16 to 20 in half a second", n >= 16 && n <= 20);
    /* sleeping between two buffers, as a player task does */
    SetSignal(0, sigmask);
    rec[0].count = 0;
    for (i = 0; i < 10; i++)
    {
        Wait(sigmask);
        wakes++;
    }
    P_LONG("woken", wakes);
    P_LONG("once each buffer", rec[0].count >= 9 && rec[0].count <= 11);
    CUSTOM->aud[0].ac_len = 50;
    Delay(5);
    rec[0].count = 0;
    Delay(25);
    n = rec[0].count;
    P_LONG("half the length: 33 to 39", n >= 33 && n <= 39);
    CUSTOM->aud[0].ac_per = 250;
    Delay(5);
    rec[0].count = 0;
    Delay(25);
    n = rec[0].count;
    P_LONG("half the period: 67 to 75", n >= 67 && n <= 75);
    CUSTOM->dmacon = DMAF_AUD0;
    Delay(2);
    rec[0].count = 0;
    Delay(5);
    /* as long as each request is answered it goes on, once a word */
    P_LONG("after it was stopped: over 500", rec[0].count > 500);

    /* a byte written to a register arrives in both halves of the word */
    P_SECTION("byte writes");
    CUSTOM->intena = AUDBITS;
    CUSTOM->intreq = AUDBITS;
    *(volatile UBYTE *)&CUSTOM->intreq = 0x81;          /* 0x8181 */
    P_HEX("even address", CUSTOM->intreqr & AUDBITS);
    CUSTOM->intreq = AUDBITS;
    *((volatile UBYTE *)&CUSTOM->intreq + 1) = 0x82;    /* 0x8282 */
    P_HEX("odd address", CUSTOM->intreqr & AUDBITS);
    CUSTOM->intreq = 0x0002;

    CUSTOM->intena = AUDBITS;
    CUSTOM->intreq = AUDBITS;
    for (i = 0; i < 4; i++)
        SetIntVector(INTB_AUD0 + i, old[i]);
    if (intena & AUDBITS)
        CUSTOM->intena = INTF_SETCLR | (intena & AUDBITS);
    FreeSignal(sig);
    FreeMem(sample, 200);
    return 0;
}
