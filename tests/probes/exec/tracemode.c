/*
 * Probe: the CPU's trace mode (T1 in the status register).  Debuggers step
 * with it (Aztec C's sdb runs to main() that way): after every instruction
 * the task's tc_TrapCode is called with exception number 9.  Which
 * instructions are reported, with which addresses, and does the flag
 * survive library calls and a task switch?
 */
#include <exec/types.h>
#include <exec/tasks.h>
#include <exec/execbase.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern void trap_code(void), traced(void), traced_end(void), code_long(void), code_long_end(void);

LONG trace_n;
ULONG trace_pc[64];
UWORD trace_fmt;
LONG other;

/* trap #0 starts the trace; exception 9 is recorded and ends it at one of
 * the two end labels (a TRAP while tracing would be traced inside its own
 * handler, in supervisor mode, which takes 3.1 down) */
__asm__(
"   .text\n"
"   .even\n"
"   .globl _trap_code\n"
"_trap_code:\n"
"   cmp.l   #9,(sp)\n"
"   beq.s   1f\n"
"   cmp.l   #32,(sp)\n"
"   beq.s   2f\n"
"   addq.l  #1,_other\n"
"   addq.l  #4,sp\n"
"   rte\n"
"2: or.w    #0x8000,4(sp)\n"
"   addq.l  #4,sp\n"
"   rte\n"
"1: movem.l d0/a0,-(sp)\n"
"   move.l  _trace_n,d0\n"
"   cmp.l   #64,d0\n"
"   bge.s   4f\n"
"   lea     _trace_pc,a0\n"
"   add.l   d0,d0\n"
"   add.l   d0,d0\n"
"   move.l  14(sp),(a0,d0.l)\n"
"4: move.w  18(sp),_trace_fmt\n"
"   addq.l  #1,_trace_n\n"
"   movem.l (sp)+,d0/a0\n"
"   cmp.l   #_traced_end,6(sp)\n"
"   beq.s   5f\n"
"   cmp.l   #_code_long_end,6(sp)\n"
"   bne.s   6f\n"
"5: and.w   #0x3fff,4(sp)\n"
"6: addq.l  #4,sp\n"
"   rte\n"
"   .globl _traced\n"
"_traced:\n"
"   trap    #0\n"
"   moveq   #2,d0\n"
"   nop\n"
"1: subq.l  #1,d0\n"
"   bne.s   1b\n"
"   bsr.s   2f\n"
"   move.w  d0,ccr\n"
"   .globl _traced_end\n"
"_traced_end:\n"
"   nop\n"
"   rts\n"
"2: nop\n"
"   rts\n"
"   .globl _code_long\n"
"_code_long:\n"
"   movem.l d2-d7/a2-a6,-(sp)\n"
"   move.l  4.w,a6\n"
"   trap    #0\n"
"   jsr     -132(a6)\n"                 /* Forbid() */
"   jsr     -138(a6)\n"                 /* Permit() */
"   move.l  #60000,d2\n"
"1: subq.l  #1,d2\n"                    /* long enough for a switch */
"   bne.s   1b\n"
"   .globl _code_long_end\n"
"_code_long_end:\n"
"   movem.l (sp)+,d2-d7/a2-a6\n"
"   rts\n");

int main(void)
{
    struct Task *me = FindTask(NULL);
    APTR old = me->tc_TrapCode;
    LONG i;

    me->tc_TrapCode = (APTR)trap_code;
    traced();
    me->tc_TrapCode = old;
    P_LONG("exceptions", trace_n);
    for (i = 0; i < trace_n && i < 64; i++)
        P_LONG("  next instruction at", trace_pc[i] - (ULONG)traced);
    P_HEX("format", trace_fmt);
    P_LONG("others", other);

    trace_n = 0;
    me->tc_TrapCode = (APTR)trap_code;
    code_long();
    me->tc_TrapCode = old;
    P_BOOL("a long loop is traced to its end", trace_n >= 120000);
    P_LONG("others", other);
    return 0;
}
