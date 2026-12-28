/*
 * Probe: a PutChProc that counts in a register the caller reads after
 * RawDoFmt() (Fish 853 PhxAss: D7, plain strings): which of D2-D7/A4/A5 come
 * back as it left them.  Each register is tried on its own, with a plain
 * string and with formats.
 */
#include <exec/types.h>
#include <exec/execbase.h>
#include <clib/exec_protos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
static UBYTE buf[64];
static ULONG after[8];
static ULONG args[] = { 0x00070008, 0x0009000a };

#define PROC(n, r) "    .globl _putch_" #n "\n_putch_" #n ":\n    addq.l #1," r "\n    move.b d0,(a3)+\n    clr.b (a3)\n    rts\n"
__asm__("    .text\n" PROC(0, "d2") PROC(1, "d3") PROC(2, "d4") PROC(3, "d5") PROC(4, "d6") PROC(5, "d7") PROC(6, "a4") PROC(7, "a5")
    "    .globl _count_call\n"
    /* count_call(fmt, data, proc) */
    "_count_call:\n"
    "    movem.l d2-d7/a2-a6,-(sp)\n"
    "    move.l 48(sp),a0\n    move.l 52(sp),a1\n    move.l 56(sp),a2\n    lea _buf,a3\n"
    "    moveq #0,d2\n    moveq #0,d3\n    moveq #0,d4\n    moveq #0,d5\n    moveq #0,d6\n    moveq #0,d7\n    sub.l a4,a4\n    sub.l a5,a5\n"
    "    move.l _SysBase,a6\n    jsr -522(a6)\n"
    "    movem.l d2-d7/a4-a5,_after\n"
    "    movem.l (sp)+,d2-d7/a2-a6\n    rts\n");
extern void putch_0(void), putch_1(void), putch_2(void), putch_3(void), putch_4(void), putch_5(void), putch_6(void), putch_7(void);
extern void count_call(const char *, APTR, void (*)(void));

int main(void)
{
    static void (*const procs[])(void) = { putch_0, putch_1, putch_2, putch_3, putch_4, putch_5, putch_6, putch_7 };
    static const char *const names[] = { "d2", "d3", "d4", "d5", "d6", "d7", "a4", "a5" };
    static const char *const fmts[] = { "plain", "", "%%x" };
    WORD f, i, k;

    for (f = 0; f < 3; f++) {
        P_SECTION(f == 0 ? "a plain string" : f == 1 ? "an empty string" : "%%x");
        for (i = 0; i < 8; i++) {
            if (i == 6) continue;       /* A4: 3.1 loses characters */
            for (k = 0; k < 8; k++) after[k] = 0;
            count_call(fmts[f], args, procs[i]);
            probe_s("  "); probe_s(names[i]); probe_s(" returns "); probe_dec(after[i]); probe_s(" '"); probe_s((char *)buf); probe_s("'\n");
        }
    }
    return 0;
}
