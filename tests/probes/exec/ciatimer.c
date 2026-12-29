/*
 * Probe: the timers of the CIA chips.  Music players take their tempo from
 * one: AddICRVector() of ciab.resource (or ciaa), then the timer's latch and
 * control register.  E clock 709379 Hz on PAL.  Checks one-shot and
 * continuous mode, the counter, a mask that is switched off, the interrupt
 * level, and that requests of a masked timer wait in the ICR.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/interrupts.h>
#include <hardware/cia.h>
#include <dos/dos.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

struct Rec
{
    ULONG count, a1, a5, a6, sr;
    struct Task *task;
    ULONG mask;
};
struct Rec rec;

/* the toolchain's inline/cia.h does not compile */
static LONG cia_call(LONG lvo, struct Library *base, LONG d, struct Interrupt *irq)
{
    register struct Library *a6 __asm("a6") = base;
    register LONG d0 __asm("d0") = d;
    register struct Interrupt *a1 __asm("a1") = irq;
    register LONG a0 __asm("a0") = lvo;

    __asm volatile ("jsr a6@(0,a0:l)" : "+r" (d0), "+r" (a1), "+r" (a0) : "r" (a6) : "d1", "memory", "cc");
    return d0;
}
#define AddICRVector(b, n, i) ((struct Interrupt *)cia_call(-6, b, n, i))
#define RemICRVector(b, n, i) cia_call(-12, b, n, i)
#define AbleICR(b, m)         cia_call(-18, b, m, NULL)

void handler(void);
__asm(
"       .text\n"
"       .globl  _handler\n"
"_handler:\n"
"       addq.l  #1,(a1)\n"
"       move.l  a1,4(a1)\n"
"       move.l  a5,8(a1)\n"
"       move.l  a6,12(a1)\n"
"       move.w  sr,18(a1)\n"
"       move.l  24(a1),d0\n"
"       beq.s   1f\n"
"       move.l  20(a1),a1\n"
"       move.l  4,a6\n"
"       jsr     -324(a6)\n"         /* Signal() */
"1:     moveq   #0,d0\n"
"       rts\n"
);

static void one(const char *name, volatile struct CIA *cia, const char *which)
{
    struct Library *base = OpenResource((STRPTR)name);
    struct Interrupt irq, *other = NULL;
    volatile UBYTE *lo, *hi, *cr;
    LONG bit, sig = AllocSignal(-1), a, b, i;

    P_SECTION(which);
    irq.is_Node.ln_Type = NT_INTERRUPT;
    irq.is_Node.ln_Pri = 0;
    irq.is_Node.ln_Name = (char *)"ciatimer";
    irq.is_Data = &rec;
    irq.is_Code = handler;
    /* the first timer nobody has */
    for (bit = 1; bit >= 0; bit--)
        if (!(other = AddICRVector(base, bit, &irq)))
            break;
    P_LONG("free timer", bit);
    if (bit < 0)
        return;
    lo = bit ? &cia->ciatblo : &cia->ciatalo;
    hi = bit ? &cia->ciatbhi : &cia->ciatahi;
    cr = bit ? &cia->ciacrb : &cia->ciacra;
    rec.count = rec.mask = 0;
    rec.task = FindTask(NULL);

    /* continuous, 14187 E clocks: 50 a second */
    *cr = (*cr & 0x80) | CIACRAF_LOAD;
    *lo = 14187 & 0xff;
    *hi = 14187 >> 8;
    AbleICR(base, 0x80 | (1 << bit));
    *cr = (*cr & 0x80) | CIACRAF_START | CIACRAF_LOAD;
    P_HEX("control", *cr & 0x7f);
    rec.count = 0;
    Delay(50);
    a = rec.count;
    P_LONG("48 to 52 in a second", a >= 48 && a <= 52);
    P_LONG("A1 is_Data", rec.a1 == (ULONG)&rec);
    P_LONG("A5 is_Code", rec.a5 == (ULONG)handler);
    P_HEX("SR", rec.sr & 0x2700);
    a = *hi;
    P_LONG("counter below the latch", a <= (14187 >> 8));
    for (b = i = 0; i < 10000; i++)
        if (*hi != a)
            b = 1;
    P_LONG("counter runs", b);

    /* a new latch counts from the next underflow on */
    *lo = 7093 & 0xff;
    *hi = 7093 >> 8;
    Delay(2);
    rec.count = 0;
    Delay(25);
    a = rec.count;
    P_LONG("twice as fast: 48 to 52", a >= 48 && a <= 52);

    /* a task woken by it */
    SetSignal(0, 1UL << sig);
    rec.count = 0;
    rec.mask = 1UL << sig;
    for (i = 0; i < 20; i++)
        Wait(1UL << sig);
    P_LONG("woken each time", rec.count >= 19 && rec.count <= 22);
    rec.mask = 0;

    /* masked: the request waits */
    AbleICR(base, 1 << bit);
    rec.count = 0;
    Delay(5);
    P_LONG("masked", rec.count);
    AbleICR(base, 0x80 | (1 << bit));
    for (i = 0; i < 100; i++)
        ;
    /* CIA-B's ICR is read at every frame for graphics.library's TOD alarm,
     * which takes the masked request with it */
    if (bit == 0)
        P_LONG("unmasked: at once", rec.count);

    /* stopped, then one-shot: writing the high byte starts it */
    *cr = *cr & 0x80;
    Delay(2);
    rec.count = 0;
    Delay(5);
    P_LONG("stopped", rec.count);
    *cr = (*cr & 0x80) | CIACRAF_RUNMODE;
    *lo = 0x00;
    *hi = 0x10;
    a = *cr & 1;
    Delay(5);
    P_LONG("one-shot started by the high byte", a);
    P_LONG("one-shot", rec.count);
    P_LONG("stopped itself", !(*cr & 1));
    P_HEX("counter reloaded", *hi << 8 | *lo);

    RemICRVector(base, bit, &irq);
    other = AddICRVector(base, bit, &irq);
    P_LONG("removed, free again", other == NULL);
    RemICRVector(base, bit, &irq);
    FreeSignal(sig);
}

int main(void)
{
    one("ciab.resource", (volatile struct CIA *)0xbfd000, "ciab.resource");
    one("ciaa.resource", (volatile struct CIA *)0xbfe001, "ciaa.resource");
    return 0;
}
