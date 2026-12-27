/*
 * Probe: TRAP handlers a program writes straight into the exception vector
 * table at address $80, as Blitz Basic 2 programs do (Fish 937 Knit).
 * (On a machine whose VBR is not 0 this fails; the reference here is an
 * A4000 without 68040.library.)
 */
#include <exec/types.h>
#include <exec/execbase.h>
#include <clib/exec_protos.h>
#include "probe.h"

static volatile ULONG hits, size;

/* counts, and measures the frame: rte needs it untouched */
asm("	.text\n	.even\n_handler:\n	addq.l	#1,_hits\n	rte\n"
    "_skip:\n	addq.l	#8,2(sp)\n	addq.l	#1,_hits\n	rte\n");
extern void handler(void), skip(void);

int main(void)
{
    volatile ULONG *vec = (volatile ULONG *)0x80;
    ULONG old0, old1;

    asm volatile("" : "=a"(vec) : "0"(vec));
    old0 = vec[0]; old1 = vec[1];
    vec[0] = (ULONG)handler;
    vec[1] = (ULONG)skip;
    asm volatile("trap #0" : : : "memory");
    asm volatile("trap #0" : : : "memory");
    P_LONG("after two trap #0", hits);
    asm volatile("trap #1\n	.long 0x4e714e71,0x4afc4afc" : : : "memory");
    P_LONG("after trap #1 with data behind it", hits);
    vec[0] = old0; vec[1] = old1;
    probe_flush();
    return 0;
}
