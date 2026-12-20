/*
 * ffpregs - what the mathffp.library functions leave in D1, A0 and A1.
 * Assembler programs rely on it: AMICUS "Solve" divides a whole matrix row
 * by the D1 it loaded once.  The table holds what Kickstart 34.5 returned;
 * Kickstart 40.68 returns the same.  Only V33 calls are used.
 */
#include <exec/types.h>
#include <exec/libraries.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static const struct { WORD lvo; ULONG d0, d1, result, d1after; } table[] =
{
    { -30, 0xc0000042UL, 0x80000043UL, 0x00000003UL, 0x8000001eUL },
    { -30, 0xc00000c2UL, 0xa0000045UL, 0xfffffffdUL, 0xa000001eUL },
    { -30, 0xa1234545UL, 0xb3000041UL, 0x00000014UL, 0xb300001bUL },
    { -30, 0x80000041UL, 0x80000041UL, 0x00000001UL, 0x8000001fUL },
    { -30, 0x00000000UL, 0xc8000047UL, 0x00000000UL, 0xc8000000UL },
    { -30, 0xc8000047UL, 0xc80000c7UL, 0x00000064UL, 0xc8000019UL },
    { -30, 0xffffff7fUL, 0xffffff7fUL, 0x7fffffffUL, 0xffffff1fUL },
    { -30, 0x80000001UL, 0xffffff7fUL, 0x00000000UL, 0xffffffc0UL },
    { -30, 0xffffff41UL, 0x8000004aUL, 0x00000001UL, 0x8000001fUL },
    { -30, 0xc0000042UL, 0x00000000UL, 0x00000003UL, 0x0000001eUL },
    { -30, 0x00000000UL, 0x00000000UL, 0x00000000UL, 0x00000000UL },
    { -30, 0xa0000045UL, 0xc00000c2UL, 0x00000014UL, 0xc000001bUL },
    { -36, 0xffd23940UL, 0x80000043UL, 0xb71b00d6UL, 0xffffffd6UL },
    { -36, 0xffe50fc7UL, 0xa0000045UL, 0xd781c8d5UL, 0xffffffd5UL },
    { -36, 0xfff7e64eUL, 0xb3000041UL, 0x819b20d4UL, 0xffffffd4UL },
    { -36, 0x000abcd5UL, 0x80000041UL, 0xabcd5054UL, 0x00000054UL },
    { -36, 0x001d935cUL, 0xc8000047UL, 0xec9ae055UL, 0x00000055UL },
    { -36, 0x003069e3UL, 0xc80000c7UL, 0xc1a78c56UL, 0x00000056UL },
    { -36, 0x0043406aUL, 0xffffff7fUL, 0x8680d457UL, 0x00000057UL },
    { -36, 0x005616f1UL, 0xffffff7fUL, 0xac2de257UL, 0x00000057UL },
    { -36, 0x0068ed78UL, 0x8000004aUL, 0xd1daf057UL, 0x00000057UL },
    { -36, 0x007bc3ffUL, 0x00000000UL, 0xf787fe57UL, 0x00000057UL },
    { -36, 0x008e9a86UL, 0x00000000UL, 0x8e9a8658UL, 0x00000058UL },
    { -36, 0x00a1710dUL, 0xc00000c2UL, 0xa1710d58UL, 0x00000058UL },
    { -42, 0xc0000042UL, 0x80000043UL, 0x00000001UL, 0x80000009UL },
    { -42, 0xc00000c2UL, 0xa0000045UL, 0x00000001UL, 0xa0000002UL },
    { -42, 0xa1234545UL, 0xb3000041UL, 0xffffffffUL, 0xb3000000UL },
    { -42, 0x80000041UL, 0x80000041UL, 0x00000000UL, 0x80000004UL },
    { -42, 0x00000000UL, 0xc8000047UL, 0x00000001UL, 0xc8000009UL },
    { -42, 0xc8000047UL, 0xc80000c7UL, 0xffffffffUL, 0xc800000bUL },
    { -42, 0xffffff7fUL, 0xffffff7fUL, 0x00000000UL, 0xffff0004UL },
    { -42, 0x80000001UL, 0xffffff7fUL, 0x00000001UL, 0xffff0009UL },
    { -42, 0xffffff41UL, 0x8000004aUL, 0x00000001UL, 0x80000009UL },
    { -42, 0xc0000042UL, 0x00000000UL, 0xffffffffUL, 0x00000000UL },
    { -42, 0x00000000UL, 0x00000000UL, 0x00000000UL, 0x00000004UL },
    { -42, 0xa0000045UL, 0xc00000c2UL, 0xffffffffUL, 0xc000000bUL },
    { -48, 0xc0000042UL, 0x80000043UL, 0x00000001UL, 0x80000000UL },
    { -48, 0xc00000c2UL, 0xa0000045UL, 0x00000001UL, 0xa0000000UL },
    { -48, 0xa1234545UL, 0xb3000041UL, 0x00000001UL, 0xb3000000UL },
    { -48, 0x80000041UL, 0x80000041UL, 0x00000001UL, 0x80000000UL },
    { -48, 0x00000000UL, 0xc8000047UL, 0x00000001UL, 0xc8000000UL },
    { -48, 0xc8000047UL, 0xc80000c7UL, 0xffffffffUL, 0xc8000008UL },
    { -48, 0xffffff7fUL, 0xffffff7fUL, 0x00000001UL, 0xffff0000UL },
    { -48, 0x80000001UL, 0xffffff7fUL, 0x00000001UL, 0xffff0000UL },
    { -48, 0xffffff41UL, 0x8000004aUL, 0x00000001UL, 0x80000000UL },
    { -48, 0xc0000042UL, 0x00000000UL, 0x00000000UL, 0x00000004UL },
    { -48, 0x00000000UL, 0x00000000UL, 0x00000000UL, 0x00000004UL },
    { -48, 0xa0000045UL, 0xc00000c2UL, 0xffffffffUL, 0xc0000008UL },
    { -54, 0xc0000042UL, 0x80000043UL, 0xc0000042UL, 0x80000043UL },
    { -54, 0xc00000c2UL, 0xa0000045UL, 0xc0000042UL, 0xa0000045UL },
    { -54, 0xa1234545UL, 0xb3000041UL, 0xa1234545UL, 0xb3000041UL },
    { -54, 0x80000041UL, 0x80000041UL, 0x80000041UL, 0x80000041UL },
    { -54, 0x00000000UL, 0xc8000047UL, 0x00000000UL, 0xc8000047UL },
    { -54, 0xc8000047UL, 0xc80000c7UL, 0xc8000047UL, 0xc80000c7UL },
    { -54, 0xffffff7fUL, 0xffffff7fUL, 0xffffff7fUL, 0xffffff7fUL },
    { -54, 0x80000001UL, 0xffffff7fUL, 0x80000001UL, 0xffffff7fUL },
    { -54, 0xffffff41UL, 0x8000004aUL, 0xffffff41UL, 0x8000004aUL },
    { -54, 0xc0000042UL, 0x00000000UL, 0xc0000042UL, 0x00000000UL },
    { -54, 0x00000000UL, 0x00000000UL, 0x00000000UL, 0x00000000UL },
    { -54, 0xa0000045UL, 0xc00000c2UL, 0xa0000045UL, 0xc00000c2UL },
    { -60, 0xc0000042UL, 0x80000043UL, 0xc00000c2UL, 0x80000043UL },
    { -60, 0xc00000c2UL, 0xa0000045UL, 0xc0000042UL, 0xa0000045UL },
    { -60, 0xa1234545UL, 0xb3000041UL, 0xa12345c5UL, 0xb3000041UL },
    { -60, 0x80000041UL, 0x80000041UL, 0x800000c1UL, 0x80000041UL },
    { -60, 0x00000000UL, 0xc8000047UL, 0x00000000UL, 0xc8000047UL },
    { -60, 0xc8000047UL, 0xc80000c7UL, 0xc80000c7UL, 0xc80000c7UL },
    { -60, 0xffffff7fUL, 0xffffff7fUL, 0xffffffffUL, 0xffffff7fUL },
    { -60, 0x80000001UL, 0xffffff7fUL, 0x80000081UL, 0xffffff7fUL },
    { -60, 0xffffff41UL, 0x8000004aUL, 0xffffffc1UL, 0x8000004aUL },
    { -60, 0xc0000042UL, 0x00000000UL, 0xc00000c2UL, 0x00000000UL },
    { -60, 0x00000000UL, 0x00000000UL, 0x00000000UL, 0x00000000UL },
    { -60, 0xa0000045UL, 0xc00000c2UL, 0xa00000c5UL, 0xc00000c2UL },
    { -66, 0xc0000042UL, 0x80000043UL, 0xe0000043UL, 0x80000043UL },
    { -66, 0xc00000c2UL, 0xa0000045UL, 0x88000045UL, 0xa0000045UL },
    { -66, 0xa1234545UL, 0xb3000041UL, 0xac534545UL, 0xb3000041UL },
    { -66, 0x80000041UL, 0x80000041UL, 0x80000042UL, 0x80000041UL },
    { -66, 0x00000000UL, 0xc8000047UL, 0xc8000047UL, 0xc8000047UL },
    { -66, 0xc8000047UL, 0xc80000c7UL, 0x00000000UL, 0xc80000c7UL },
    { -66, 0xffffff7fUL, 0xffffff7fUL, 0xffffff7fUL, 0xffffff7fUL },
    { -66, 0x80000001UL, 0xffffff7fUL, 0xffffff7fUL, 0xffffff7fUL },
    { -66, 0xffffff41UL, 0x8000004aUL, 0x8080004aUL, 0x8000004aUL },
    { -66, 0xc0000042UL, 0x00000000UL, 0xc0000042UL, 0x00000000UL },
    { -66, 0x00000000UL, 0x00000000UL, 0x00000000UL, 0x00000000UL },
    { -66, 0xa0000045UL, 0xc00000c2UL, 0x88000045UL, 0xc00000c2UL },
    { -72, 0xc0000042UL, 0x80000043UL, 0x800000c1UL, 0x80000043UL },
    { -72, 0xc00000c2UL, 0xa0000045UL, 0xb80000c5UL, 0xa0000045UL },
    { -72, 0xa1234545UL, 0xb3000041UL, 0x95f34545UL, 0xb3000041UL },
    { -72, 0x80000041UL, 0x80000041UL, 0x00000000UL, 0x80000041UL },
    { -72, 0x00000000UL, 0xc8000047UL, 0xc80000c7UL, 0xc8000047UL },
    { -72, 0xc8000047UL, 0xc80000c7UL, 0xc8000048UL, 0xc80000c7UL },
    { -72, 0xffffff7fUL, 0xffffff7fUL, 0x00000000UL, 0xffffff7fUL },
    { -72, 0x80000001UL, 0xffffff7fUL, 0xffffffffUL, 0xffffff7fUL },
    { -72, 0xffffff41UL, 0x8000004aUL, 0xff0000c9UL, 0x8000004aUL },
    { -72, 0xc0000042UL, 0x00000000UL, 0xc0000042UL, 0x00000000UL },
    { -72, 0x00000000UL, 0x00000000UL, 0x00000000UL, 0x00000000UL },
    { -72, 0xa0000045UL, 0xc00000c2UL, 0xb8000045UL, 0xc00000c2UL },
    { -78, 0xc0000042UL, 0x80000043UL, 0xc0000044UL, 0x80000043UL },
    { -78, 0xc00000c2UL, 0xa0000045UL, 0xf00000c6UL, 0xa0000045UL },
    { -78, 0xa1234545UL, 0xb3000041UL, 0xe1575245UL, 0xb3000041UL },
    { -78, 0x80000041UL, 0x80000041UL, 0x80000041UL, 0x80000041UL },
    { -78, 0x00000000UL, 0xc8000047UL, 0x00000000UL, 0xc8000047UL },
    { -78, 0xc8000047UL, 0xc80000c7UL, 0x9c4000ceUL, 0xc80000c7UL },
    { -78, 0xffffff7fUL, 0xffffff7fUL, 0xffffff7fUL, 0xffffff7fUL },
    { -78, 0x80000001UL, 0xffffff7fUL, 0xffffff3fUL, 0xffffff7fUL },
    { -78, 0xffffff41UL, 0x8000004aUL, 0xffffff4aUL, 0x8000004aUL },
    { -78, 0xc0000042UL, 0x00000000UL, 0x00000000UL, 0x00000000UL },
    { -78, 0x00000000UL, 0x00000000UL, 0x00000000UL, 0x00000000UL },
    { -78, 0xa0000045UL, 0xc00000c2UL, 0xf00000c6UL, 0xc00000c2UL },
    { -84, 0xc0000042UL, 0x80000043UL, 0xc0000040UL, 0x80000043UL },
    { -84, 0xc00000c2UL, 0xa0000045UL, 0x99999abeUL, 0xa0000045UL },
    { -84, 0xa1234545UL, 0xb3000041UL, 0xe6743b44UL, 0xb3000041UL },
    { -84, 0x80000041UL, 0x80000041UL, 0x80000041UL, 0x80000041UL },
    { -84, 0x00000000UL, 0xc8000047UL, 0x00000000UL, 0xc8000047UL },
    { -84, 0xc8000047UL, 0xc80000c7UL, 0x800000c1UL, 0xc80000c7UL },
    { -84, 0xffffff7fUL, 0xffffff7fUL, 0x80000041UL, 0xffffff7fUL },
    { -84, 0x80000001UL, 0xffffff7fUL, 0x00000000UL, 0xffffff7fUL },
    { -84, 0xffffff41UL, 0x8000004aUL, 0xffffff38UL, 0x8000004aUL },
    { -84, 0xa0000045UL, 0xc00000c2UL, 0xd55555c3UL, 0xc00000c2UL },
    { -90, 0xc0000042UL, 0x80000043UL, 0xc0000042UL, 0x80000042UL },
    { -90, 0xc00000c2UL, 0xa0000045UL, 0xc00000c2UL, 0xc0000042UL },
    { -90, 0xa1234545UL, 0xb3000041UL, 0xa0000045UL, 0xb3000045UL },
    { -90, 0x80000041UL, 0x80000041UL, 0x80000041UL, 0x80000041UL },
    { -90, 0x00000000UL, 0xc8000047UL, 0x00000000UL, 0xc8000000UL },
    { -90, 0xc8000047UL, 0xc80000c7UL, 0xc8000047UL, 0xc8000047UL },
    { -90, 0xffffff7fUL, 0xffffff7fUL, 0xffffff7fUL, 0xffffff7fUL },
    { -90, 0x80000001UL, 0xffffff7fUL, 0x00000000UL, 0xffffffc0UL },
    { -90, 0xffffff41UL, 0x8000004aUL, 0x80000041UL, 0x80000041UL },
    { -90, 0xc0000042UL, 0x00000000UL, 0xc0000042UL, 0x00000042UL },
    { -90, 0x00000000UL, 0x00000000UL, 0x00000000UL, 0x00000000UL },
    { -90, 0xa0000045UL, 0xc00000c2UL, 0xa0000045UL, 0xc0000045UL },
    { -96, 0xc0000042UL, 0x80000043UL, 0xc0000042UL, 0xc0000042UL },
    { -96, 0xc00000c2UL, 0xa0000045UL, 0xc00000c2UL, 0xa0000042UL },
    { -96, 0xa1234545UL, 0xb3000041UL, 0xa8000045UL, 0x80000041UL },
    { -96, 0x80000041UL, 0x80000041UL, 0x80000041UL, 0x80000041UL },
    { -96, 0x00000000UL, 0xc8000047UL, 0x00000000UL, 0xc8000000UL },
    { -96, 0xc8000047UL, 0xc80000c7UL, 0xc8000047UL, 0xc8000047UL },
    { -96, 0xffffff7fUL, 0xffffff7fUL, 0xffffff7fUL, 0xffffff7fUL },
    { -96, 0x80000001UL, 0xffffff7fUL, 0x80000041UL, 0x80000041UL },
    { -96, 0xffffff41UL, 0x8000004aUL, 0x80000042UL, 0x80000041UL },
    { -96, 0xc0000042UL, 0x00000000UL, 0xc0000042UL, 0xc0000042UL },
    { -96, 0x00000000UL, 0x00000000UL, 0x00000000UL, 0x00000000UL },
    { -96, 0xa0000045UL, 0xc00000c2UL, 0xa0000045UL, 0xa0000045UL },
    { -90, 0x80000081UL, 0x12345678UL, 0x800000c1UL, 0x80000041UL },
    { -90, 0xc0000040UL, 0x12345678UL, 0x00000000UL, 0x123456ffUL },
    { -90, 0xc00000c0UL, 0x12345678UL, 0x800000c1UL, 0x80000041UL },
    { -90, 0xffffff3fUL, 0x12345678UL, 0x00000000UL, 0x123456feUL },
    { -90, 0xffffffbfUL, 0x12345678UL, 0x800000c1UL, 0x80000041UL },
    { -90, 0xa00000c5UL, 0x12345678UL, 0xa00000c5UL, 0xa0000045UL },
    { -90, 0xa12345c5UL, 0x12345678UL, 0xa80000c5UL, 0x80000041UL },
    { -90, 0xc1234556UL, 0x12345678UL, 0xc1234456UL, 0x12345656UL },
    { -90, 0xc12345d6UL, 0x12345678UL, 0xc12348d6UL, 0x80000041UL },
    { -90, 0xc1234557UL, 0x12345678UL, 0xc1234457UL, 0x12345657UL },
    { -90, 0xc1234558UL, 0x12345678UL, 0xc1234558UL, 0x12345658UL },
    { -90, 0xc1234559UL, 0x12345678UL, 0xc1234559UL, 0x12345659UL },
    { -90, 0xc12345d9UL, 0x12345678UL, 0xc12345d9UL, 0xc1234559UL },
    { -90, 0x80000001UL, 0x12345678UL, 0x00000000UL, 0x123456c0UL },
    { -90, 0x800000c1UL, 0x12345678UL, 0x800000c1UL, 0x80000041UL },
    { -90, 0xffffffc1UL, 0x12345678UL, 0x800000c2UL, 0x80000041UL },
    { -90, 0xfffffffeUL, 0x12345678UL, 0xfffffffeUL, 0xffffff7eUL },
    { -96, 0x80000081UL, 0x12345678UL, 0x00000000UL, 0x123456c0UL },
    { -96, 0xc0000040UL, 0x12345678UL, 0x80000041UL, 0x80000041UL },
    { -96, 0xc00000c0UL, 0x12345678UL, 0x00000000UL, 0x123456ffUL },
    { -96, 0xffffff3fUL, 0x12345678UL, 0x80000041UL, 0x80000041UL },
    { -96, 0xffffffbfUL, 0x12345678UL, 0x00000000UL, 0x123456feUL },
    { -96, 0xa00000c5UL, 0x12345678UL, 0xa00000c5UL, 0x12345645UL },
    { -96, 0xa12345c5UL, 0x12345678UL, 0xa00000c5UL, 0x12345645UL },
    { -96, 0xc1234556UL, 0x12345678UL, 0xc1234856UL, 0x80000041UL },
    { -96, 0xc12345d6UL, 0x12345678UL, 0xc12344d6UL, 0x12345656UL },
    { -96, 0xc1234557UL, 0x12345678UL, 0xc1234657UL, 0x80000041UL },
    { -96, 0xc1234558UL, 0x12345678UL, 0xc1234558UL, 0xc1234558UL },
    { -96, 0xc1234559UL, 0x12345678UL, 0xc1234559UL, 0xc1234559UL },
    { -96, 0xc12345d9UL, 0x12345678UL, 0xc12345d9UL, 0x12345659UL },
    { -96, 0x80000001UL, 0x12345678UL, 0x80000041UL, 0x80000041UL },
    { -96, 0x800000c1UL, 0x12345678UL, 0x800000c1UL, 0x12345641UL },
    { -96, 0xffffffc1UL, 0x12345678UL, 0x800000c1UL, 0x12345641UL },
    { -96, 0xfffffffeUL, 0x12345678UL, 0xfffffffeUL, 0x1234567eUL },
};

/* regs: d0 d1 a0 a1, in and out */
void call_regs(void *base, LONG lvo, ULONG *regs);
__asm__("\t.text\n\t.even\n\t.globl _call_regs\n_call_regs:\n"
"\tmovem.l d2-d7/a2-a6,-(sp)\n"
"\tmove.l 48(sp),a6\n\tmove.l a6,a2\n\tadd.l 52(sp),a2\n\tmove.l 56(sp),a3\n"
"\tmovem.l (a3),d0-d1/a0-a1\n\tmove.l a3,-(sp)\n\tjsr (a2)\n\tmove.l (sp)+,a3\n"
"\tmovem.l d0-d1/a0-a1,(a3)\n"
"\tmovem.l (sp)+,d2-d7/a2-a6\n\trts\n");

static void print(const char *s)
{
    LONG n = 0;
    while (s[n])
        n++;
    Write(Output(), (APTR)s, n);
}

static void hex(ULONG v)
{
    char b[10];
    int i;
    for (i = 7; i >= 0; i--, v >>= 4)
        b[i] = "0123456789abcdef"[v & 15];
    b[8] = ' ';
    b[9] = 0;
    print(b);
}

int main(int argc, char **argv)
{
    struct Library *base = OpenLibrary((STRPTR)"mathffp.library", 0);
    int i, bad = 0;

    if (!base)
    {
        print("FAIL: no mathffp.library\n");
        return 20;
    }
    for (i = 0; i < (int)(sizeof(table) / sizeof(table[0])); i++)
    {
        ULONG r[4];
        r[0] = table[i].d0;
        r[1] = table[i].d1;
        r[2] = 0x11111110UL;
        r[3] = 0x22222220UL;
        call_regs(base, table[i].lvo, r);
        if (r[0] != table[i].result || r[1] != table[i].d1after || r[2] != 0x11111110UL || r[3] != 0x22222220UL)
        {
            bad++;
            print("FAIL: ");
            hex(-table[i].lvo); hex(table[i].d0); hex(table[i].d1);
            print("-> "); hex(r[0]); hex(r[1]); hex(r[2]); hex(r[3]);
            print("\n");
        }
    }
    CloseLibrary(base);
    print(bad ? "FAIL: ffpregs\n" : "PASS: ffpregs\n");
    return bad ? 10 : 0;
}
