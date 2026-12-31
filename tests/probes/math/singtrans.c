/*
 * Probe: mathieeesingtrans.library - its header, and the results of its 17
 * functions for special values and a spread of ordinary ones, as bits.
 *
 * The reference is AmigaOS 3.1 on a 68030 with a 68882 (Copperline):
 * without 68040.library, 3.1's library needs FPU instructions a 68040 does
 * not have.  Left out are values the emulated 68882 gets wrong: sin(-0),
 * angles from 2^63 up and exponential functions far out of range.
 */
#include <exec/types.h>
#include <exec/libraries.h>
#include <exec/tasks.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;

/* D0, D1, A0 in; D0 out.  An exception in the call ends it with
 * 0xdead0000 + its number (3.1's software Atan() runs into one). */
ULONG fcall(APTR base, LONG lvo, ULONG d0, ULONG d1, ULONG *a0);
void ftrap(void);
asm("	.text\n"
    "	.even\n"
    "	.globl _fcall\n"
    "	.globl _ftrap\n"
    "_fcall:\n"
    "	movem.l	d2-d7/a2-a6,-(sp)\n"
    "	move.l	48(sp),a6\n"
    "	move.l	52(sp),d0\n"
    "	lea	0(a6,d0.l),a1\n"
    "	move.l	56(sp),d0\n"
    "	move.l	60(sp),d1\n"
    "	move.l	64(sp),a0\n"
    "	move.l	sp,_fcall_sp\n"
    "	jsr	(a1)\n"
    "1:	movem.l	(sp)+,d2-d7/a2-a6\n"
    "	rts\n"
    "_ftrap:\n"
    "	move.l	(sp)+,_fcall_trap\n"
    "	move.l	#2f,2(sp)\n"
    "	rte\n"
    "2:	move.l	_fcall_sp,sp\n"
    "	move.l	_fcall_trap,d0\n"
    "	or.l	#0xdead0000,d0\n"
    "	bra.s	1b\n");
ULONG fcall_sp = 0, fcall_trap = 0;

static const char *const names[17] = {"Atan", "Sin", "Cos", "Tan", "Sincos", "Sinh", "Cosh", "Tanh", "Exp",
                                      "Log", "Pow", "Sqrt", "Tieee", "Fieee", "Asin", "Acos", "Log10"};
static const ULONG v[] = {
    0x00000000, 0x80000000, 0x7f800000, 0xff800000, 0x7fc00000, 0xffc00000, 0x7f800001, 0xff812345,
    0x7f7fffff, 0xff7fffff, 0x00800000, 0x80800000, 0x00000001, 0x807fffff, 0x00400000,
    0x3f800000, 0xbf800000, 0x3f800001, 0x3f7fffff, 0xbf800001, 0x3f000000, 0xbf000000,
    0x40000000, 0xc0000000, 0x40400000, 0x41200000, 0x42c80000, 0x447a0000, 0xc47a0000,
    0x40490fdb, 0xc0490fdb, 0x3fc90fdb, 0x3f490fdb, 0x40c90fdb, 0x402df854, 0x3eaaaaab,
    0x3dcccccd, 0xbdcccccd, 0x38d1b717, 0x322bcc77, 0x42b17217, 0x42b17218, 0x42b17219, 0xc2aeac50, 0xc2cff1b5,
    0x42b2d4fc, 0x42b30000, 0xc2b30000, 0x47c35000, 0x4b7fffff, 0x4f000000, 0x5f000000, 0x7e967699, 0x0da24260,
    0x3ecccccd, 0xbf666666, 0x3f4ccccd, 0x4019999a, 0xc0e00000, 0x41b80000};
static const ULONG pw[][2] = {
    /* base, exponent */
    {0x40000000, 0x41200000}, {0x40000000, 0xc1200000}, {0x40000000, 0x3f000000}, {0x41200000, 0x40000000},
    {0x41200000, 0x42180000}, {0x41200000, 0x421c0000}, {0x41200000, 0xc2380000}, {0x3fc00000, 0x40200000},
    {0xc0000000, 0x40400000}, {0xc0000000, 0x40000000}, {0xc0000000, 0x3f000000}, {0xc0000000, 0xc0400000},
    {0x00000000, 0x3f800000}, {0x00000000, 0x3f000000}, {0x00000000, 0xbf800000}, {0x00000000, 0xbf000000},
    {0x80000000, 0x40400000}, {0x80000000, 0xc0400000}, {0x00000000, 0x00000000}, {0x40400000, 0x00000000},
    {0x3f800000, 0x7f800000}, {0x3f800000, 0xff800000}, {0x3f800000, 0x7fc00000}, {0x40000000, 0x7f800000},
    {0x40000000, 0xff800000}, {0x3f000000, 0x7f800000}, {0x3f000000, 0xff800000}, {0x7f800000, 0x3f800000},
    {0x7f800000, 0xbf800000}, {0xff800000, 0x40400000}, {0xff800000, 0x40000000}, {0x7f800000, 0x00000000},
    {0x7fc00000, 0x00000000}, {0x7fc00000, 0x3f800000}, {0x40000000, 0x7fc00000},
    {0xbf800000, 0x4b800000}, {0xbf800000, 0x7f800000}, {0x7f800000, 0x7f800000}, {0x7f800000, 0xff800000}};

static int skip(int f, ULONG x)
{
    ULONG mag = x & 0x7fffffff;

    if ((f == 1 || f == 4) && x == 0x80000000)
        return 1;
    if (f >= 1 && f <= 4)
        return mag >= 0x5f000000 && mag < 0x7f800000;
    if (f == 5 || f == 6 || f == 8)
        return mag >= 0x47000000 && mag < 0x7f800000;
    return 0;
}

int main(void)
{
    struct Library *b;
    ULONG c;
    int f, i;

    FindTask(NULL)->tc_TrapCode = (APTR)ftrap;
    P_LONG("version 41 refused", OpenLibrary((STRPTR)"mathieeesingtrans.library", 41) == NULL);
    b = OpenLibrary((STRPTR)"mathieeesingtrans.library", 0);
    if (!b) {
        probe_s("no library\n");
        return 20;
    }
    probe_s("name "); probe_s((char *)b->lib_Node.ln_Name); probe_ch('\n');
    P_LONG("version", b->lib_Version);
    P_LONG("revision", b->lib_Revision);
    P_LONG("flags", b->lib_Flags);
    P_LONG("open count", b->lib_OpenCnt);
    P_LONG("vectors", b->lib_NegSize / 6);
    for (f = 0; f < 17; f++) {
        LONG lvo = -30 - 6 * f;

        probe_s("-- IEEESP"); probe_s(names[f]); probe_ch('\n');
        if (f == 10) {
            for (i = 0; i < (int)(sizeof(pw) / sizeof(pw[0])); i++) {
                probe_hex(pw[i][0], 8); probe_ch('^'); probe_hex(pw[i][1], 8); probe_ch(' ');
                probe_hex(fcall(b, lvo, pw[i][0], pw[i][1], &c), 8); probe_ch('\n');
            }
            continue;
        }
        for (i = 0; i < (int)(sizeof(v) / sizeof(v[0])); i++) {
            if (skip(f, v[i]))
                continue;
            c = 0x55555555;
            probe_hex(v[i], 8); probe_ch(' ');
            probe_flush();
            probe_hex(fcall(b, lvo, v[i], 0, &c), 8);
            if (f == 4) {
                probe_ch(' '); probe_hex(c, 8);
            }
            probe_ch('\n');
        }
    }
    CloseLibrary(b);
    return 0;
}
