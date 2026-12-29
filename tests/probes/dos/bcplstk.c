/*
 * Probe: the third entry of the BCPL call routine, "jsr 22(a5)".  Routines
 * compiled with stack checking start with
 *     move.l #bytes,d0; jsr 22(a5)
 * (MetaComCo's Macro Assembler 11.00) and go on after it: with room for the
 * frame it returns, and no register or stack change may be visible.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include "probe.h"

extern ULONG regs0[15], regs1[15], sp0, sp1;
extern ULONG stk_seg[];

__asm__(
"        .text\n"
"        .balign 4\n"
"        .globl _stk_seg\n"
"        .long  256\n"
"_stk_seg:\n"
"        .long  0\n"
"        move.l  #0x11111111,d1\n"
"        move.l  #0x22222222,d2\n"
"        move.l  #0x33333333,d3\n"
"        move.l  #0x44444444,d4\n"
"        move.l  #0x55555555,d5\n"
"        move.l  #0x66666666,d6\n"
"        move.l  #0x77777777,d7\n"
"        lea     0x1234.w,a0\n"
"        lea     0x2344.w,a3\n"
"        lea     0x3454.w,a4\n"
"        move.l  #0x34,d0\n"
"        movem.l d0-d7/a0-a6,_regs0\n"
"        move.l  sp,_sp0\n"
"        jsr     22(a5)\n"
"        movem.l d0-d7/a0-a6,_regs1\n"
"        move.l  sp,_sp1\n"
"        moveq   #7,d0\n"
"        rts\n"
"        .balign 4\n"
);

ULONG regs0[15] = { 1 }, regs1[15] = { 1 }, sp0 = 1, sp1 = 1;

int main(void)
{
    static const char *const names[15] = { "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7",
                                           "a0", "a1", "a2", "a3", "a4", "a5", "a6" };
    LONG rc, i;

    P_SECTION("jsr 22(a5)");
    rc = RunCommand(MKBADDR(stk_seg), 8000, (STRPTR)"\n", 1);
    P_LONG("rc", rc);
    P_BOOL("stack pointer unchanged", sp0 == sp1);
    for (i = 0; i < 15; i++)
        if (regs0[i] != regs1[i])
        {
            probe_s("changed: ");
            probe_s(names[i]);
            if (i < 8 || i == 8 || i == 11 || i == 12)
                P_HEX("", regs1[i]);
            else
                probe_ch('\n');
        }
    probe_flush();
    return 0;
}
