/*
 * Probe: the BCPL globals 0x20 (address, n) -> the n bytes there as a
 * number, and 0x24 (address, n, value): value stored in n bytes.
 * MetaComCo's linker 2.30 patches 16-bit references with n = 2.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include "probe.h"

extern ULONG pack_seg[];

__asm__(
"        .text\n"
"        .balign 4\n"
"        .long  512\n"
"_pack_seg:\n"
"        .long  0\n"
"        movem.l d2-d7/a2-a6,-(sp)\n"
"        move.l  #_buf1,d1\n"
"        moveq   #1,d2\n"
"        move.l  #0x11223344,d3\n"
"        moveq   #12,d0\n"
"        movea.l 0x24(a2),a4\n"
"        jsr     (a5)\n"
"        move.l  d1,_ret1\n"
"        move.l  #_buf2,d1\n"
"        moveq   #2,d2\n"
"        move.l  #0x11223344,d3\n"
"        moveq   #12,d0\n"
"        movea.l 0x24(a2),a4\n"
"        jsr     (a5)\n"
"        move.l  #_buf3,d1\n"
"        moveq   #3,d2\n"
"        move.l  #0x11223344,d3\n"
"        moveq   #12,d0\n"
"        movea.l 0x24(a2),a4\n"
"        jsr     (a5)\n"
"        move.l  #_buf4,d1\n"
"        moveq   #4,d2\n"
"        move.l  #0x11223344,d3\n"
"        moveq   #12,d0\n"
"        movea.l 0x24(a2),a4\n"
"        jsr     (a5)\n"
"        move.l  #_buf6,d1\n"
"        moveq   #6,d2\n"
"        move.l  #0x11223344,d3\n"
"        moveq   #12,d0\n"
"        movea.l 0x24(a2),a4\n"
"        jsr     (a5)\n"
"        move.l  #_src,d1\n"
"        moveq   #1,d2\n"
"        moveq   #12,d0\n"
"        movea.l 0x20(a2),a4\n"
"        jsr     (a5)\n"
"        move.l  d1,_get1\n"
"        move.l  #_src,d1\n"
"        moveq   #2,d2\n"
"        moveq   #12,d0\n"
"        movea.l 0x20(a2),a4\n"
"        jsr     (a5)\n"
"        move.l  d1,_get2\n"
"        move.l  #_src,d1\n"
"        moveq   #4,d2\n"
"        moveq   #12,d0\n"
"        movea.l 0x20(a2),a4\n"
"        jsr     (a5)\n"
"        move.l  d1,_get4\n"
"        move.l  #_src,d1\n"
"        moveq   #6,d2\n"
"        moveq   #12,d0\n"
"        movea.l 0x20(a2),a4\n"
"        jsr     (a5)\n"
"        move.l  d1,_get6\n"
"        movem.l (sp)+,d2-d7/a2-a6\n"
"        moveq   #0,d0\n"
"        rts\n"
"        .balign 4\n"
);

ULONG buf1[2] = { 0xeeeeeeee, 0xeeeeeeee }, buf2[2] = { 0xeeeeeeee, 0xeeeeeeee }, buf3[2] = { 0xeeeeeeee, 0xeeeeeeee },
      buf4[2] = { 0xeeeeeeee, 0xeeeeeeee }, buf6[2] = { 0xeeeeeeee, 0xeeeeeeee }, src[2] = { 0x81828384, 0x85868788 };
ULONG ret1 = 1, get1 = 1, get2 = 1, get4 = 1, get6 = 1;

static void show(const char *name, ULONG *b)
{
    probe_s(name);
    probe_s(": ");
    P_HEX("first long", b[0]);
    P_HEX("  second long", b[1]);
}

int main(void)
{
    P_SECTION("global 0x24 (address, n, 0x11223344)");
    P_LONG("rc", RunCommand(MKBADDR(pack_seg), 8000, (STRPTR)"\n", 1));
    show("n 1", buf1);
    show("n 2", buf2);
    show("n 3", buf3);
    show("n 4", buf4);
    show("n 6", buf6);
    P_SECTION("global 0x20 (address, n)");
    P_HEX("n 1", get1);
    P_HEX("n 2", get2);
    P_HEX("n 4", get4);
    P_HEX("n 6", get6);
    probe_flush();
    return 0;
}
