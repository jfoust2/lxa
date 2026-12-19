/*
 * ffpround - mathffp.library and mathtrans.library results bit for bit:
 * rounding, overflow, underflow, condition codes, arguments outside the
 * domain. The table holds what Kickstart 34.5 returned; Kickstart 40.68
 * returns the same. Only V33 calls are used.
 */
#include <exec/types.h>
#include <exec/libraries.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

/* lib: 0 mathffp, 1 mathtrans; nzv: N 4, Z 2, V 1, or 8 = not compared */
static const struct { WORD lib, lvo; ULONG d0, d1, result; WORD nzv; } table[] =
{
    { 0, -78, 0xa266593cUL, 0x8366db45UL, 0xa6b73f40UL, 0 },
    { 0, -78, 0xb14bb44bUL, 0x8cbec6b7UL, 0xc2f30cc1UL, 4 },
    { 0, -66, 0xffffffffUL, 0x00000000UL, 0xffffffffUL, 4 },
    { 0, -66, 0xffffffffUL, 0x80000001UL, 0xffffffffUL, 4 },
    { 0, -66, 0xffffffffUL, 0x80000041UL, 0xffffffffUL, 4 },
    { 0, -66, 0xffffffffUL, 0x800000c1UL, 0xffffffffUL, 4 },
    { 0, -66, 0xffffffffUL, 0xffffff7fUL, 0x00000000UL, 2 },
    { 0, -66, 0xffffffffUL, 0xffffffffUL, 0xffffffffUL, 5 },
    { 0, -72, 0xffffffffUL, 0x00000000UL, 0xffffffffUL, 4 },
    { 0, -72, 0xffffffffUL, 0x80000001UL, 0xffffffffUL, 4 },
    { 0, -72, 0xffffffffUL, 0x80000041UL, 0xffffffffUL, 4 },
    { 0, -72, 0xffffffffUL, 0x800000c1UL, 0xffffffffUL, 4 },
    { 0, -72, 0xffffffffUL, 0xffffff7fUL, 0xffffffffUL, 5 },
    { 0, -72, 0xffffffffUL, 0xffffffffUL, 0x00000000UL, 2 },
    { 0, -84, 0xffffffffUL, 0x80000001UL, 0xffffffffUL, 5 },
    { 0, -84, 0xffffffffUL, 0x80000041UL, 0xffffffffUL, 4 },
    { 0, -84, 0xffffffffUL, 0x800000c1UL, 0xffffff7fUL, 0 },
    { 0, -84, 0xffffffffUL, 0xffffff7fUL, 0x800000c1UL, 4 },
    { 0, -84, 0xffffffffUL, 0xffffffffUL, 0x80000041UL, 0 },
    { 0, -84, 0xffffffffUL, 0xffffff01UL, 0xffffffffUL, 5 },
    { 0, -84, 0xc0000081UL, 0x80000001UL, 0xc00000c1UL, 4 },
    { 0, -84, 0xc0000081UL, 0x80000041UL, 0xc0000081UL, 4 },
    { 0, -84, 0xc0000081UL, 0x800000c1UL, 0xc0000001UL, 0 },
    { 0, -84, 0xc0000081UL, 0xffffff7fUL, 0x00000000UL, 2 },
    { 0, -84, 0xc0000081UL, 0xffffffffUL, 0x00000000UL, 2 },
    { 0, -84, 0xc0000081UL, 0xffffff01UL, 0xc00001c0UL, 4 },
    { 0, -30, 0x971e1de0UL, 0x8393253dUL, 0x80000000UL, 3 },
    { 0, -30, 0xf2e2e15bUL, 0xc825d8c6UL, 0x07971708UL, 0 },
    { 0, -30, 0xe36b25e0UL, 0xacef30dbUL, 0x80000000UL, 3 },
    { 0, -30, 0xf9a6b2dcUL, 0xff4013bdUL, 0xf06594e0UL, 4 },
    { 0, -84, 0xc00000dbUL, 0xc000009cUL, 0xffffffffUL, 5 },
    { 0, -84, 0xc00000dbUL, 0xffffff9eUL, 0xc000017dUL, 0 },
    { 0, -84, 0xc00000dbUL, 0xffffff9cUL, 0xc000017fUL, 0 },
    { 0, -84, 0x80000042UL, 0xa0000044UL, 0xcccccd3eUL, 0 },
    { 0, -30, 0xff88904cUL, 0xb4ab60c2UL, 0x00000ff8UL, 0 },
    { 0, -30, 0x80000040UL, 0x00000000UL, 0x00000000UL, 2 },
    { 0, -30, 0xa132bd5cUL, 0x8d48bf3aUL, 0x0a132bd0UL, 0 },
    { 0, -30, 0xb11c93dbUL, 0xf3b24e4aUL, 0xfa771b68UL, 4 },
    { 0, -30, 0x00000000UL, 0x00000000UL, 0x00000000UL, 2 },
    { 0, -30, 0xc8a673bbUL, 0xf15797ccUL, 0x00000000UL, 2 },
    { 0, -30, 0x803418e1UL, 0x00000000UL, 0x80000000UL, 3 },
    { 0, -30, 0xc00000e0UL, 0x00000000UL, 0x80000000UL, 3 },
    { 0, -30, 0xec570cdeUL, 0x00000000UL, 0xc4ea3d00UL, 4 },
    { 0, -30, 0xbcfb5161UL, 0x00000000UL, 0x7fffffffUL, 1 },
    { 0, -30, 0xc00000deUL, 0x00000000UL, 0xd0000000UL, 4 },
    { 0, -30, 0xc00000e2UL, 0x00000000UL, 0x80000000UL, 3 },
    { 0, -36, 0xb5822d3bUL, 0xb1e705d6UL, 0x94fba6dfUL, 4 },
    { 0, -36, 0xbbd234c5UL, 0xfa4b40c4UL, 0x885b96dfUL, 4 },
    { 0, -36, 0x00000000UL, 0x00000000UL, 0x00000000UL, 2 },
    { 0, -36, 0x80000040UL, 0x80000040UL, 0x800000e0UL, 4 },
    { 0, -36, 0x8000017fUL, 0x8000017fUL, 0xfffffddfUL, 4 },
    { 0, -54, 0xb29f8ae0UL, 0x96908a49UL, 0xb29f8a60UL, 0 },
    { 0, -54, 0xa88fb23fUL, 0x9acf0e59UL, 0xa88fb23fUL, 0 },
    { 0, -54, 0xc59ebb49UL, 0xddab724bUL, 0xc59ebb49UL, 0 },
    { 0, -54, 0xffffff01UL, 0x00000000UL, 0xffffff01UL, 0 },
    { 0, -54, 0xe97c5745UL, 0xae567344UL, 0xe97c5745UL, 0 },
    { 0, -54, 0x8c4d4bbbUL, 0xf1145ac3UL, 0x8c4d4b3bUL, 0 },
    { 0, -60, 0x9eb2f2c5UL, 0x9e134cd9UL, 0x9eb2f245UL, 0 },
    { 0, -60, 0x80fdf44eUL, 0xefbdf1d0UL, 0x80fdf4ceUL, 4 },
    { 0, -60, 0x89042444UL, 0xdbfb6248UL, 0x890424c4UL, 4 },
    { 0, -60, 0xc807f242UL, 0xcb91894cUL, 0xc807f2c2UL, 4 },
    { 0, -60, 0x84b4b94bUL, 0xc8ea955aUL, 0x84b4b9cbUL, 4 },
    { 0, -60, 0xcf3e903fUL, 0xe308c05aUL, 0xcf3e90bfUL, 4 },
    { 0, -66, 0xb784bc0eUL, 0xfb8ef664UL, 0xfb8ef664UL, 0 },
    { 0, -66, 0x87d08145UL, 0x82ed0e45UL, 0x855ec746UL, 0 },
    { 0, -66, 0xb3351d22UL, 0x870c1966UL, 0x870c1966UL, 0 },
    { 0, -66, 0xaf897cd5UL, 0xacbfbdbaUL, 0xaf897cd5UL, 4 },
    { 0, -66, 0x92bcd0eeUL, 0xef2f3b8cUL, 0x92bcd0eeUL, 4 },
    { 0, -66, 0xd9bc540dUL, 0x8533ceb5UL, 0x8533ceb5UL, 4 },
    { 0, -66, 0xf7f47d03UL, 0x80000081UL, 0xd7f47d03UL, 0 },
    { 0, -66, 0xffffff01UL, 0xc0000001UL, 0xdfffff02UL, 0 },
    { 0, -66, 0xffffffffUL, 0x800000fdUL, 0xffffffffUL, 5 },
    { 0, -66, 0xc00000ffUL, 0x800000ffUL, 0xffffffffUL, 5 },
    { 0, -66, 0xffffff01UL, 0x80000083UL, 0x80000082UL, 4 },
    { 0, -66, 0xa53eafffUL, 0xc00000ffUL, 0xffffffffUL, 5 },
    { 0, -72, 0x800000c1UL, 0x8000017fUL, 0x800001ffUL, 4 },
    { 0, -72, 0x80000001UL, 0xffffffffUL, 0xffffff7fUL, 0 },
    { 0, -72, 0x9bdb81d2UL, 0xb5d68e16UL, 0x9bdb81d2UL, 4 },
    { 0, -72, 0xffffff41UL, 0xffffff81UL, 0xffffff41UL, 0 },
    { 0, -72, 0x8000017fUL, 0x80000041UL, 0x8000017fUL, 0 },
    { 0, -72, 0xadd96e02UL, 0x9a76ab04UL, 0xde00a083UL, 4 },
    { 0, -72, 0x9b375483UL, 0xffffff84UL, 0xb2645504UL, 0 },
    { 0, -72, 0x8000007fUL, 0xffffffffUL, 0xffffff7fUL, 1 },
    { 0, -72, 0xc0000082UL, 0xc0000084UL, 0x90000004UL, 0 },
    { 0, -72, 0x800000ffUL, 0xffffff7fUL, 0xffffffffUL, 5 },
    { 0, -72, 0x8ae11f82UL, 0xffffff01UL, 0x85708f83UL, 4 },
    { 0, -78, 0xeff4e3b7UL, 0xcc293649UL, 0xbf5dc6c0UL, 4 },
    { 0, -78, 0xb95f51eeUL, 0xbcb51a4aUL, 0x88a523f8UL, 4 },
    { 0, -78, 0xf9aedbb7UL, 0xea193b90UL, 0xe4527007UL, 0 },
    { 0, -78, 0xe0fcebb5UL, 0xaf6ea5c3UL, 0x9a2e2238UL, 0 },
    { 0, -78, 0x98ad2d53UL, 0xd3d56986UL, 0xfcac0698UL, 4 },
    { 0, -78, 0xcea77337UL, 0xd4fecc39UL, 0xabf05a30UL, 0 },
    { 0, -78, 0x800000eaUL, 0x80000056UL, 0xffffffffUL, 5 },
    { 0, -78, 0xffffffb4UL, 0xffffff0dUL, 0xfffffe81UL, 4 },
    { 0, -78, 0xba06fc6fUL, 0x800000ceUL, 0xba06fcfcUL, 4 },
    { 0, -78, 0xc0000035UL, 0xffffff8aUL, 0x00000000UL, 2 },
    { 0, -78, 0x8000002fUL, 0x841a7790UL, 0x00000000UL, 2 },
    { 0, -78, 0xfcb8e0aaUL, 0x80000014UL, 0x00000000UL, 2 },
    { 0, -78, 0xc7a71041UL, 0xb894f841UL, 0x8ff44142UL, 0 },
    { 0, -78, 0xd9275841UL, 0x85319141UL, 0xe1f6f841UL, 0 },
    { 0, -78, 0xffffff39UL, 0xc0000088UL, 0xbfffff81UL, 4 },
    { 0, -78, 0xc00000c4UL, 0x82c8047aUL, 0xc42c06fdUL, 4 },
    { 0, -78, 0x800000a8UL, 0x80000018UL, 0x00000000UL, 2 },
    { 0, -78, 0xf8195741UL, 0xf7124841UL, 0xef722b42UL, 0 },
    { 0, -84, 0xdfc743c4UL, 0xf2c4594bUL, 0xebf9f1b9UL, 4 },
    { 0, -84, 0x97a8eec4UL, 0xb0adcd37UL, 0xdbbf9fcdUL, 4 },
    { 0, -84, 0xbc2891b8UL, 0xeff7a441UL, 0xc8baccb7UL, 4 },
    { 0, -84, 0xda6ce841UL, 0xb3cc5134UL, 0x9b7fc84eUL, 0 },
    { 0, -84, 0xd5d43ec9UL, 0xd030d0ccUL, 0x8377733eUL, 0 },
    { 0, -84, 0xca5e4544UL, 0xe322ebc8UL, 0xe4159bbcUL, 4 },
    { 0, -84, 0x8000001bUL, 0xc0000059UL, 0xaaaaab02UL, 0 },
    { 0, -84, 0xc0000022UL, 0xfa81f561UL, 0xc435a701UL, 0 },
    { 0, -84, 0x8000008cUL, 0xe10857ccUL, 0x00000000UL, 2 },
    { 0, -84, 0x8000006eUL, 0x80000030UL, 0x8000007fUL, 0 },
    { 0, -84, 0xed651462UL, 0xffffffa1UL, 0xffffffffUL, 5 },
    { 0, -84, 0x8000008cUL, 0xf6f6afcdUL, 0x00000000UL, 2 },
    { 0, -84, 0xc00000d5UL, 0x80000017UL, 0xc00000ffUL, 4 },
    { 0, -84, 0xc00000e8UL, 0xe8a4cca9UL, 0xd3469d7fUL, 0 },
    { 0, -84, 0xc0000002UL, 0xffffff42UL, 0x00000000UL, 2 },
    { 0, -84, 0xb89257fdUL, 0x800000bdUL, 0xffffff7fUL, 1 },
    { 0, -84, 0x80000025UL, 0xe9e88ce4UL, 0x8c16cb81UL, 4 },
    { 0, -84, 0xffffffb7UL, 0xfffffff7UL, 0x80000001UL, 0 },
    { 0, -90, 0xedd3c74cUL, 0xf830cadfUL, 0xedd0004cUL, 0 },
    { 0, -90, 0xba326ed5UL, 0xc14da642UL, 0xba3270d5UL, 4 },
    { 0, -90, 0xea56034bUL, 0x941b58bfUL, 0xea40004bUL, 0 },
    { 0, -90, 0x809221cdUL, 0x970997d8UL, 0x809800cdUL, 4 },
    { 0, -90, 0xfa8fd145UL, 0xb5551dbfUL, 0xf8000045UL, 0 },
    { 0, -90, 0xbf66f3d5UL, 0x880017c3UL, 0xbf66f8d5UL, 4 },
    { 0, -90, 0x800000bfUL, 0x00000000UL, 0x800000c1UL, 4 },
    { 0, -90, 0xc00000c4UL, 0x00000000UL, 0xc00000c4UL, 4 },
    { 0, -90, 0x80000043UL, 0x00000000UL, 0x80000043UL, 0 },
    { 0, -90, 0xc0000044UL, 0x00000000UL, 0xc0000044UL, 0 },
    { 0, -90, 0xffffff3eUL, 0x00000000UL, 0x00000000UL, 2 },
    { 0, -90, 0x800000beUL, 0x00000000UL, 0x800000c1UL, 4 },
    { 0, -96, 0x9b36d1d7UL, 0xd25e2b5bUL, 0x9b36d0d7UL, 4 },
    { 0, -96, 0xe723f8e1UL, 0xc94b25d0UL, 0xe723f8e1UL, 4 },
    { 0, -96, 0xbbf5d03fUL, 0xb85428c1UL, 0x80000041UL, 0 },
    { 0, -96, 0xb2265b3cUL, 0xb6c23ad7UL, 0x80000041UL, 0 },
    { 0, -96, 0xd3ffdcbeUL, 0xf9b194bfUL, 0x00000000UL, 2 },
    { 0, -96, 0xb088ae3bUL, 0x9426ddc7UL, 0x80000041UL, 0 },
    { 0, -96, 0xffffffc4UL, 0x00000000UL, 0xf00000c4UL, 4 },
    { 0, -96, 0x8000003fUL, 0x00000000UL, 0x80000041UL, 0 },
    { 0, -96, 0xc0000040UL, 0x00000000UL, 0x80000041UL, 0 },
    { 0, -96, 0xc00000c2UL, 0x00000000UL, 0xc00000c2UL, 4 },
    { 0, -96, 0xffffff44UL, 0x00000000UL, 0x80000045UL, 0 },
    { 0, -96, 0x800000c2UL, 0x00000000UL, 0x800000c2UL, 4 },
    { 0, -84, 0x98a4cd41UL, 0x853e6841UL, 0x92a2f241UL, 0 },
    { 0, -84, 0x93012041UL, 0x9fa80241UL, 0xebb6a140UL, 0 },
    { 0, -84, 0xa4d08e41UL, 0xed2a6c41UL, 0xb1e73c40UL, 0 },
    { 0, -84, 0xc5695e41UL, 0x86104f41UL, 0xbc7b9041UL, 0 },
    { 0, -84, 0xb0326941UL, 0xa471b341UL, 0x8925ec41UL, 0 },
    { 0, -84, 0xfd609141UL, 0x9fdb5b41UL, 0xcae21e41UL, 0 },
    { 0, -84, 0xe896b741UL, 0xc16ab341UL, 0x99ec5f41UL, 0 },
    { 0, -84, 0xc373a841UL, 0xd21c9d41UL, 0xee236640UL, 0 },
    { 0, -84, 0xce915041UL, 0xb0343241UL, 0x960ea241UL, 0 },
    { 0, -84, 0xc2d30e41UL, 0x8da79941UL, 0xb00b6441UL, 0 },
    { 0, -84, 0xb517b341UL, 0xa5fd2941UL, 0x8ba5a041UL, 0 },
    { 0, -84, 0xd474ef41UL, 0x8b373041UL, 0xc3573741UL, 0 },
    { 1, -84, 0x00000000UL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -84, 0x80000041UL, 0x00000000UL, 0x00000000UL, 8 },
    { 1, -84, 0x800000c1UL, 0x00000000UL, 0x00000000UL, 8 },
    { 1, -84, 0x80000042UL, 0x00000000UL, 0xb1721840UL, 8 },
    { 1, -84, 0x800000c2UL, 0x00000000UL, 0xb1721840UL, 8 },
    { 1, -96, 0x00000000UL, 0x00000000UL, 0x00000000UL, 8 },
    { 1, -96, 0x80000041UL, 0x00000000UL, 0x80000041UL, 8 },
    { 1, -96, 0x800000c1UL, 0x00000000UL, 0x80000041UL, 8 },
    { 1, -96, 0x80000141UL, 0x00000000UL, 0x80000041UL, 8 },
    { 1, -96, 0x800001c1UL, 0x00000000UL, 0x80000041UL, 8 },
    { 1, -96, 0x80000042UL, 0x00000000UL, 0xb504f341UL, 8 },
    { 1, -96, 0x800000c2UL, 0x00000000UL, 0xb504f341UL, 8 },
    { 1, -96, 0xffffff40UL, 0x00000000UL, 0xffffff40UL, 8 },
    { 1, -96, 0xffffffc0UL, 0x00000000UL, 0xffffff40UL, 8 },
    { 1, -96, 0xffffff7fUL, 0x00000000UL, 0xb504f360UL, 8 },
    { 1, -96, 0xffffffffUL, 0x00000000UL, 0xb504f360UL, 8 },
    { 1, -114, 0x00000000UL, 0x00000000UL, 0x00000000UL, 8 },
    { 1, -114, 0x80000041UL, 0x00000000UL, 0xc90fdb41UL, 8 },
    { 1, -114, 0x800000c1UL, 0x00000000UL, 0xc90fdbc1UL, 8 },
    { 1, -114, 0x80000141UL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -114, 0x800001c1UL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -114, 0x80000042UL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -114, 0x800000c2UL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -114, 0xffffff40UL, 0x00000000UL, 0xc9048a41UL, 8 },
    { 1, -114, 0xffffff7fUL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -114, 0xffffffffUL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -120, 0x00000000UL, 0x00000000UL, 0xc90fdb41UL, 8 },
    { 1, -120, 0x80000041UL, 0x00000000UL, 0x00000000UL, 8 },
    { 1, -120, 0x800000c1UL, 0x00000000UL, 0xc90fdb42UL, 8 },
    { 1, -120, 0x80000141UL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -120, 0x800001c1UL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -120, 0x80000042UL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -120, 0x800000c2UL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -120, 0xffffff40UL, 0x00000000UL, 0xb504f335UL, 8 },
    { 1, -120, 0xffffff7fUL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -120, 0xffffffffUL, 0x00000000UL, 0xffffffffUL, 8 },
    { 1, -126, 0x00000000UL, 0x00000000UL, 0xde5bd8feUL, 8 },
    { 1, -126, 0x80000041UL, 0x00000000UL, 0x00000000UL, 8 },
    { 1, -126, 0x800000c1UL, 0x00000000UL, 0x00000000UL, 8 },
    { 1, -126, 0x80000042UL, 0x00000000UL, 0x9a209b3fUL, 8 },
    { 1, -126, 0x800000c2UL, 0x00000000UL, 0x9a209b3fUL, 8 },
};

static ULONG call(struct Library *base, LONG lvo, ULONG a, ULONG b, WORD *nzv)
{
    register ULONG d0 __asm("d0") = a;
    register ULONG d1 __asm("d1") = b;
    register ULONG d2 __asm("d2");
    register ULONG d3 __asm("d3");
    register ULONG d4 __asm("d4");
    register APTR a0 __asm("a0") = (UBYTE *)base + lvo;
    register struct Library *a6 __asm("a6") = base;

    __asm volatile ("jsr (%%a0)\n\tsmi %%d2\n\tseq %%d3\n\tsvs %%d4"
                    : "+r"(d0), "+r"(d1), "+r"(a0), "=r"(d2), "=r"(d3), "=r"(d4)
                    : "r"(a6) : "a1", "cc", "memory");
    *nzv = (d2 & 4) | (d3 & 2) | (d4 & 1);
    return d0;
}

static void hex(ULONG v, WORD digits)
{
    char c[9];
    WORD i;

    for (i = digits; i-- > 0; v >>= 4)
        c[i] = "0123456789abcdef"[v & 15];
    c[digits] = ' ';
    Write(Output(), c, digits + 1);
}

int main(void)
{
    struct Library *lib[2];
    WORD i, bad = 0, nzv;
    ULONG r;

    lib[0] = OpenLibrary((CONST_STRPTR)"mathffp.library", 33);
    lib[1] = OpenLibrary((CONST_STRPTR)"mathtrans.library", 33);
    if (!lib[0] || !lib[1])
    {
        Write(Output(), (APTR)"FAIL: libraries\n", 16);
        return 20;
    }
    for (i = 0; i < (WORD)(sizeof(table) / sizeof(table[0])); i++)
    {
        r = call(lib[table[i].lib], table[i].lvo, table[i].d0, table[i].d1, &nzv);
        if (r == table[i].result && (table[i].nzv == 8 || nzv == table[i].nzv))
            continue;
        bad++;
        Write(Output(), (APTR)"FAIL: lib/-lvo/d0/d1 ", 21);
        hex(table[i].lib, 1);
        hex(-table[i].lvo, 2);
        hex(table[i].d0, 8);
        hex(table[i].d1, 8);
        Write(Output(), (APTR)"expected ", 9);
        hex(table[i].result, 8);
        hex(table[i].nzv, 1);
        Write(Output(), (APTR)"got ", 4);
        hex(r, 8);
        hex(nzv, 1);
        Write(Output(), (APTR)"\n", 1);
    }
    CloseLibrary(lib[1]);
    CloseLibrary(lib[0]);
    if (!bad)
        Write(Output(), (APTR)"PASS: ffpround\n", 15);
    return bad ? 20 : 0;
}
