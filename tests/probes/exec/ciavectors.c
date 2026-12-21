/*
 * Probe: which CIA interrupt (ICR) vectors are taken after boot, and by
 * whom.  Fred Fish StopWatch (disk 581) takes CIA-B timer A for itself
 * and stops with "Timer-Resource occupied" when it cannot.
 *
 * For each of ciaa.resource and ciab.resource and each ICR bit (timer A,
 * timer B, TOD alarm, serial port, FLAG) AddICRVector() either grants the
 * vector (it returns NULL; the probe gives it back at once) or returns the
 * owner's Interrupt.  All of it runs under Disable(), so a granted vector
 * never fires.
 *
 * StopWatch also reads the resource base itself: it takes the longword at
 * offset 72 of ciab.resource as "timer A is in use": the iv_Node of
 * bit 0's IntVector.
 */
#include <exec/types.h>
#include <exec/interrupts.h>
#include <hardware/cia.h>
#include <resources/cia.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static ULONG probe_irq(void) { return 0; }

/* the resource's own entry points (the NDK inline macros do not build here) */
static struct Interrupt *add_icr(struct Library *res, LONG bit, struct Interrupt *irq)
{
    register struct Interrupt *r __asm("d0");
    register struct Library *a6 __asm("a6") = res;
    register LONG d0 __asm("d0") = bit;
    register struct Interrupt *a1 __asm("a1") = irq;
    __asm volatile ("jsr -6(%%a6)" : "=r"(r) : "r"(a6), "0"(d0), "r"(a1) : "d1", "a0", "a1", "cc", "memory");
    return r;
}

static void rem_icr(struct Library *res, LONG bit, struct Interrupt *irq)
{
    register struct Library *a6 __asm("a6") = res;
    register LONG d0 __asm("d0") = bit;
    register struct Interrupt *a1 __asm("a1") = irq;
    __asm volatile ("jsr -12(%%a6)" : "+r"(d0), "+r"(a1) : "r"(a6) : "d1", "a0", "cc", "memory");
}

static struct Interrupt mine = {
    { NULL, NULL, NT_INTERRUPT, 0, (char *)"ciavectors probe" },
    NULL, (VOID (*)())probe_irq
};

static const char *bitname[5] = { "timer A", "timer B", "TOD alarm", "serial", "FLAG" };

static void scan(const char *resname)
{
    struct Library *CiaBase = (struct Library *)OpenResource((CONST_STRPTR)resname);
    struct Interrupt *owner[5];
    char label[48];
    int bit;

    P_SECTION(resname);
    P_NULL("OpenResource", CiaBase);
    if (!CiaBase)
        return;

    Disable();
    for (bit = 0; bit < 5; bit++) {
        owner[bit] = add_icr(CiaBase, bit, &mine);
        if (!owner[bit])
            rem_icr(CiaBase, bit, &mine);
    }
    Enable();

    for (bit = 0; bit < 5; bit++) {
        int n = 0;
        const char *s = bitname[bit];
        while (*s) label[n++] = *s++;
        label[n] = 0;
        if (!owner[bit])
            P_STR(label, "free");
        else
            P_STR(label, owner[bit]->is_Node.ln_Name ? owner[bit]->is_Node.ln_Name : "(no name)");
    }
}

/* 3.1 keeps a struct IntVector per ICR bit at offset 64 + 12 * bit; its
 * iv_Node is the vector's owner (NULL while the bit is free). */
static void layout(const char *resname, int bit)
{
    struct Library *CiaBase = (struct Library *)OpenResource((CONST_STRPTR)resname);
    volatile ULONG *node;
    ULONG before, during, after;
    struct Interrupt *owner;

    if (!CiaBase)
        return;
    node = (volatile ULONG *)((UBYTE *)CiaBase + 64 + 12 * bit + 8);
    P_SECTION(resname);
    P_LONG("lib_NegSize", CiaBase->lib_NegSize);
    P_LONG("lib_PosSize", CiaBase->lib_PosSize);
    P_LONG("ICR bit", bit);
    Disable();
    before = *node;
    owner = add_icr(CiaBase, bit, &mine);
    during = *node;
    if (!owner)
        rem_icr(CiaBase, bit, &mine);
    after = *node;
    Enable();
    P_NULL("AddICRVector result", owner);
    P_BOOL("iv_Node at 64+12*bit+8 is NULL before", before == 0);
    P_BOOL("iv_Node is the Interrupt while installed", during == (ULONG)&mine);
    P_BOOL("iv_Node is NULL after RemICRVector", after == 0);
}

int main(void)
{
    layout("ciab.resource", 0);
    layout("ciab.resource", 1);
    scan("ciaa.resource");
    scan("ciab.resource");
    return 0;
}
