#include <exec/types.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <exec/initializers.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>

#include <libraries/mathffp.h>
#include <inline/mathffp.h>

#include "util.h"

#if 0
asm(
"    .global ___restore_a4        \n"
"___restore_a4:                   \n"
"    _geta4:     lea ___a4_init,a4\n"
"                rts              \n"
);
#endif

#define VERSION    40
#define REVISION   1
#define EXLIBNAME  "mathffp"
#define EXLIBVER   " 40.1 (16.3.93)\r\n"

union FFP_ULONG { ULONG ul; FLOAT f; };

char __aligned _g_mathffp_ExLibName [] = EXLIBNAME ".library";
char __aligned _g_mathffp_ExLibID   [] = EXLIBNAME EXLIBVER;
char __aligned _g_mathffp_Copyright [] = "(C)opyright 2022 by G. Bartsch. Licensed under the MIT License.";

char __aligned _g_mathffp_VERSTRING [] = "\0$VER: " EXLIBNAME EXLIBVER;

//struct ExecBase        *SysBase         = (struct ExecBase*)    ((UBYTE *)EXEC_BASE_START);
extern struct ExecBase      *SysBase;

// libBase: MathBase
// baseType: struct Library *
// libname: mathffp.library
struct MathBase * __g_lxa_mathffp_InitLib  ( register struct MathBase *mathffpb    __asm("d0"),
                                                      register BPTR               seglist __asm("a0"),
                                                      register struct ExecBase   *sysb    __asm("a6"))
{
    (void)seglist;
    (void)sysb;

    DPRINTF(LOG_DEBUG, "_mathffp: InitLib() called\n");
    return mathffpb;
}

struct MathBase * __g_lxa_mathffp_OpenLib ( register struct MathBase  *MathBase __asm("a6"))
{
    DPRINTF (LOG_DEBUG, "_mathffp: OpenLib() called\n");
    ((struct Library *)MathBase)->lib_OpenCnt++;
    ((struct Library *)MathBase)->lib_Flags &= ~LIBF_DELEXP;
    return MathBase;
}

BPTR __g_lxa_mathffp_CloseLib ( register struct MathBase  *mathffpb __asm("a6"))
{
    ((struct Library *)mathffpb)->lib_OpenCnt--;
    return NULL;
}

BPTR __g_lxa_mathffp_ExpungeLib ( register struct MathBase  *mathffpb      __asm("a6"))
{
    return NULL;
}

ULONG __g_lxa_mathffp_ExtFuncLib(void)
{
    PRIVATE_FUNCTION_ERROR("_mathffp", "ExtFuncLib");
    return 0;
}

LONG mathffp_SPFix ( register struct Library *MathBase __asm("a6"),
                              register FLOAT           y        __asm("d0"));
asm(
"_mathffp_SPFix:                                                                \n"
"        move.b    d0, d1               | y.Sexp -> d1                          \n"
"        bmi.s     2f                   | negative ? -> 2f                      \n"
"        bne.s     3f                   | not zero ? -> continue                \n"
"        rts                            | zero -> done                          \n"
"3:                                                                             \n"
"        sub.b     #65, d1              | exp: remove bias, subtract 1          \n"
"        bpl.s     4f                   | >0 ? -> continue                      \n"
"        moveq     #0, d0               | 0<y<1 -> return 0                     \n"
"        rts                            | done                                  \n"
"4:                                                                             \n"
"        sub.b     #31, d1              | too large to fit in a LONG value?     \n"
"        bmi.s     5f                   | no -> continue                        \n"
"        move.l    #0x7fffffff, d0      | MAXLONG                               \n"
"        ori       #0x02, CCR           | ccr overflow bit                      \n"
"        rts                            | done                                  \n"
"5:                                                                             \n"
"        neg.b     d1                   | number of bits to shift               \n"
"        clr.b     d0                   | drop sign and exponent                \n"
"        lsr.l     d1, d0               | shift out fractional part             \n"
"        rts                            | done                                  \n"
"                                                                               \n"
"        /* y < 0 */                                                            \n"
"2:                                                                             \n"
"        sub.b     #0x80+65, d1         | remove bias, sign, exp -= 1           \n"
"        bpl.s     6f                   | anything left? -> continue            \n"
"        moveq     #0, D0               | #0 -> ret                             \n"
"        rts                            | done                                  \n"
"6:      sub.b     #31, d1              | too large to fit in a LONG value?     \n"
"        bmi.s     7f                   | no -> continue                        \n"
"        move.l    #0x80000000, d0      | MINLONG -> d0                         \n"
"        move      #0x06, ccr            | ccr zero and overflow bits           \n"
"        rts                            | done                                  \n"
"7:      neg.b     d1                   | # bits to shift                       \n"
"        clr.b     d0                   | drop sign and exponent                \n"
"        lsr.l     d1, d0               | shift out fractional part             \n"
"        neg.l     d0                   | turn negative                         \n"
"        rts                            | done                                  \n"
);

FLOAT mathffp_SPFlt ( register struct Library * MathBase __asm("a6"),
                               register LONG integer __asm("d0"));

asm(
"_mathffp_SPFlt:                                                                  \n"

"         tst.l   d0                | zero?                                       \n"
"         beq     1f                | by convention FFP 0 == 0                    \n"

"         bmi.b   5f                | negative?                                   \n"
"         moveq   #95, d1           | set positive exponent  95 = 64+31 -> 2^31   \n"
"         bra     2f                | begin conversion                            \n"

"5:       neg.l   d0                | absolute value                              \n"
"         bvc     6f                | check for overflow                          \n"
"         moveq   #-32, d1          | overflow, exponent -32 = -128+64+32 -> 2^32 \n"
"         bra	  3f                | done                                        \n"
"6:       moveq   #-33, d1          | no overflow, exp   -33 = -128+64+31 -> 2^31 \n"

"         /* optimization: skip 16 normalization loop iters for small ints */     \n"
"2:       cmp.l   #0x7fff, d0       | >0x7fff ?                                   \n"
"         bhi     4f                | yes -> no optimization possible             \n"
"         swap    d0                | use swap to shift mantissa 16 bits          \n"
"         sub.b   #0x10, d1         | adjust exponent by 16                       \n"

"         /* normalization loop */                                                \n"
"4:       add.l   d0, d0            | shift mantissa left 1 bit                   \n"
"         dbmi    d1, 4b            | loop until MSB is set                       \n"

"		  /* rounding */                                                          \n"
"         tst.b   d0                | test low byte of mantissa                   \n"
"         bpl.b   3f                | MSB not set -> done                         \n"
"         add.l   #0x100, d0        | round up : mantissa + 1                     \n"
"         bcc.b   3f                | no overflow ? -> done                       \n"
"         roxr.l  #1, d0            | rotate down and insert carry bit            \n"
"         addq.b  #1, d1            | adjust exponent                             \n"

"3:       move.b  d1, d0            | put sign+exponent into d0                   \n"

"1:       rts                       |                                             \n"
);


/*
 * SPCmp - Compare two FFP numbers
 * 
 * Input:  d0 = x (second argument)
 *         d1 = y (first argument)
 * 
 * Output: d0 = -1 if y < x
 *              0 if y == x
 *             +1 if y > x
 *         CCR set accordingly (N flag if y < x, Z flag if y == x)
 * 
 * Note: Cannot use GetCC() after jsr because condition codes are modified.
 * Instead, use Scc instructions immediately after compare.
 */
LONG mathffp_SPCmp ( register struct Library *MathBase __asm("a6"),
                              register FLOAT           y        __asm("d1"),
                              register FLOAT           x        __asm("d0"));

asm(
"_mathffp_SPCmp:                    |                             \n"
"         tst.b     d0              | x negative?                 \n"
"         bpl.s     1f              | no -> 1:                    \n"
"         tst.b     d1              | y negative?                 \n"
"         bpl.s     1f              | no -> 1:                    \n"
"                                                                 \n"
"         /* both negative -> compare x vs y reversed */          \n"
"         cmp.b     d0, d1          | compare sign+exp            \n"
"         bne.s     2f              | ne ? -> done, compute res   \n"
"         cmp.l     d0, d1          | compare significands        \n"
"         bra.s     2f              | done, compute res           \n"
"                                                                 \n"
"         /* at least one positive -> compare x vs y */           \n"
"1:       cmp.b     d1, d0          | compare sign+exp            \n"
"         bne.s     2f              | ne -> done, compute res     \n"
"         cmp.l     d1, d0          | compare significands        \n"
"                                                                 \n"
"2:                                                               \n"
"         /* the CCR of the compare is the result for the caller's \n"
"          * branch (probe math/cmpccr; Manx C branches on it) and  \n"
"          * stays in the low word of d1 (1.3 and 3.1) */          \n"
"         .short    0x42c1          | move.w ccr,d1               \n"
"         sgt       d0              | -1 if gt                    \n"
"         bgt.s     3f                                            \n"
"         slt       d0              | -1 if lt                    \n"
"         neg.b     d0              | +1 if lt, 0 if equal        \n"
"3:       ext.w     d0                                            \n"
"         ext.l     d0                                            \n"
"         move.w    d1, ccr         | the compare's CCR           \n"
"         rts                       |                             \n"
);

/*
 * SPTst - Test an FFP number
 * 
 * Input:  d1 = parm (FFP number to test)
 * 
 * Output: d0 = -1 if parm < 0
 *              0 if parm == 0
 *             +1 if parm > 0
 *         CCR set accordingly (N flag if negative, Z flag if zero)
 * 
 * Note: FFP format stores sign in bit 7 of low byte (same byte as exponent).
 *       Zero is 0x00000000.
 *       Positive has sign bit clear (0x00 - 0x7f in low byte, non-zero exponent).
 *       Negative has sign bit set (0x80 - 0xff in low byte).
 */
LONG mathffp_SPTst ( register struct Library * MathBase __asm("a6"),
                     register FLOAT parm __asm("d1"));

asm(
"_mathffp_SPTst:                                                                \n"
"         tst.b     d1              | test low byte (sign+exp)                 \n"
"         .short    0x42c1          | move.w ccr,d1 (d1 as on 1.3 and 3.1)     \n"
"         beq.s     2f              | zero ? -> return 0                       \n"
"         bmi.s     1f              | negative ? -> return -1                  \n"
"         moveq.l   #1, d0          | positive -> return 1                     \n"
"         rts                       |                                          \n"
"1:       moveq.l   #-1, d0         | negative -> return -1                    \n"
"         rts                       |                                          \n"
"2:       moveq.l   #0, d0          | zero -> return 0                         \n"
"         rts                       | done                                     \n"
);

/*
 * SPAbs - Absolute value of an FFP number
 * 
 * Input:  d0 = parm (FFP number)
 * 
 * Output: d0 = |parm| (absolute value)
 *         CCR set for result (Z if zero, else positive)
 * 
 * Note: FFP format has sign bit in bit 7 of the low byte (same byte as exponent)
 */
FLOAT mathffp_SPAbs ( register struct Library * MathBase __asm("a6"),
                               register FLOAT parm __asm("d0"));
asm(
"_mathffp_SPAbs:                                                                \n"
"         tst.b     d0              | test sign+exp byte                       \n"
"         beq.s     1f              | zero ? -> done                           \n"
"         and.b     #0x7f, d0       | clear sign bit                           \n"
"1:       tst.b     d0              | set CCR for result                       \n"
"         rts                       | done                                     \n"
);


FLOAT mathffp_SPNeg ( register struct Library *MathBase __asm("a6"),
                               register FLOAT           y        __asm("d0"));
asm(
"_mathffp_SPNeg:                                                                \n"
"         tst.b     d0        | y=0 ?                                           \n"
"         beq.s     1f        | yes -> done                                     \n"
"         eori.b    #0x80, d0 | flip sign bit                                   \n"
"1:       rts                 | done                                            \n"
);

/* x+y */
FLOAT mathffp_SPAdd ( register struct Library *MathBase __asm("a6"),
                               register FLOAT           x __asm("d1"),
                               register FLOAT           y __asm("d0"));
asm(
"_mathffp_SPAdd:                                                         \n"
"         movem.l   d3-d5, -(sp)    | save registers                     \n"
"         move.b    d1, d3          | x.Sexp -> d3                       \n"
"         bmi.s     xneg            | x negative ? -> xneg               \n"
"         bgt.s     xpos            | x positive ? -> xpos               \n"
"         /* x == 0 -> return y */                                       \n"
"         tst.b   d0                | set ccr for result                 \n"
"         movem.l (sp)+,d3-d5       | restore registers                  \n"
"         rts                       | done                               \n"
"         /* x positive */                                               \n"
"xpos:                                                                   \n"
"         move.b    d0, d4          | y.Sexp -> d4                       \n"
"         beq.s     1f              | y zero ?                           \n"
"         bgt.s     samesign        | y positive -> samesign             \n"
"         jmp       mixsign         | y negative -> mixed signs          \n"
"1:                                                                      \n"
"         /* y == 0 -> return x */                                       \n"
"         move.l  d1, d0            | x -> result                        \n"
"         tst.b   d0                | set ccr for result                 \n"
"         movem.l (sp)+, d3-d5      | restore registers                  \n"
"         rts                       | done                               \n"
"                                                                        \n"
"         /* -x, check y sign */                                         \n"
"xneg:    move.b  d0, d4            | y.Sexp -> d4                       \n"
"         bmi.s   samesign          | y negative ? -> same sign          \n"
"         bgt.s   mixsign           | y positive ? -> mix sign           \n"
"         /* y == 0 -> return x */                                       \n"
"         move.l  d1, d0            | x -> result                        \n"
"         tst.b   d0                | set ccr for result                 \n"
"         movem.l (sp)+, d3-d5      | restore registers                  \n"
"         rts                       | done                               \n"
"                                                                        \n"
"         /* x y same sign */                                            \n"
"samesign:sub.b     d3, d4          | y.Sexp - x.Sexp                    \n"
"         bmi.s     sxgty           | x>y ?                              \n"
"         move.b    d0, d3          | y.Sexp -> d3                       \n"
"                                   |                                    \n"
"         /* x.exp <= y.exp  */                                          \n"
"         cmp.b     #24, d4         | y too big for x to matter?         \n"
"         bcs.s     2f              | no -> continue                     \n"
"         /* return y */                                                 \n"
"         tst.b   d0                | set ccr for result                 \n"
"         movem.l (sp)+,d3-d5       | restore registers                  \n"
"         rts                       | done                               \n"
"2:                                                                      \n"
"         move.l    d1, d5          | x -> d5                            \n"
"         clr.b     d5              | 0 -> d5.Sexp                       \n"
"         lsr.l     d4, d5          | shift x to match y's Sexp          \n"
"         move.b    #0x80, d0       | trigger carry in y                 \n"
"         add.l     d5, d0          | add mantissas                      \n"
"         bcs.s     snorm           | carry? -> normalize                \n"
"fini:    move.b    d3, d0          | restore Sexp                       \n"
"         movem.l   (sp)+, d3-d5    | restore registers                  \n"
"         rts                       | done                               \n"
"                                                                        \n"
"         /* same sign x.exp > y.exp */                                  \n"
"sxgty:   cmp.b   #-24, d4          | y too small to matter?             \n"
"         bgt.s   3f                | no -> continue                     \n"
"         /* return x */                                                 \n"
"         move.l  d1, d0            | x -> result                        \n"
"         tst.b   d0                | set ccr for result                 \n"
"         movem.l (sp)+, d3-d5      | restore registers                  \n"
"         rts                       | done                               \n"
"3:                                                                      \n"
"         neg.b   d4                | positive exp difference            \n"
"         move.l  d1, d5            | x -> d5                            \n"
"         clr.b   d0                | y.Sexp = 0                         \n"
"         lsr.l   d4, d0            | shift y to match x's Sexp          \n"
"         move.b  #0x80, d5         | trigger carry in x                 \n"
"         add.l   d5, d0            | add mantissas                      \n"
"         bcs.s   snorm             | carry ? -> normalize               \n"
"         move.b  d3, d0            | restore Sexp                       \n"
"         movem.l (sp)+, d3-d5      | restore registers                  \n"
"         rts                       | done                               \n"
"                                                                        \n"
"         /* same sign mantissa overflow normalization */                \n"
"snorm:   roxr.l  #1, d0            | shift right, insert carry bit      \n"
"         addq.b  #1, d3            | Sexp++                             \n"
"         bvs.s   sexpovl           | Sexp overflow?                     \n"
"         bcs.s   sexpovl           | ... of a negative number           \n"
"         bra.s   fini              | finish otherwise                   \n"
"sexpovl: moveq   #-1, d0           | 0xffffffff                         \n"
"         subq.b  #1, d3            | back to the max Sexp in d3         \n"
"         move.b  d3, d0            | inject into result                 \n"
"         ori     #0x02, ccr        | set overflow bit in CCR            \n"
"         movem.l (sp)+, d3-d5      | restore registers                  \n"
"         rts                       | done                               \n"
"                                                                        \n"
"         /* x y mixed signs */                                          \n"
"mixsign: moveq   #-128, d5         | FFP sign mask -> d5                \n"
"         eor.b   d5, d4            | invert y.Sexp sign                 \n"
"         sub.b   d3, d4            | y.Sexp - x.Sexp                    \n"
"         beq.s   mxeqy             | x.Sexp == y.Sexp ?                 \n"
"         bmi.s   mxgty             | x.Sexp > y.Sexp ?                  \n"
"                                                                        \n"
"         /* x.exp <= y.exp */                                           \n"
"         cmp.b   #24, d4           | y too big for x to matter?         \n"
"         bcs.s   4f                | no -> 4f                           \n"
"         /* return y */                                                 \n"
"         tst.b   d0                | set ccr for result                 \n"
"         movem.l (sp)+,d3-d5       | restore registers                  \n"
"         rts                       | done                               \n"
"4:                                                                      \n"
"         move.b  d0, d3            | y.Sexp -> d3                       \n"
"         move.b  d5, d0            | trigger carry                      \n"
"         move.l  d1, d5            | x -> d5                            \n"
"mxadd:   clr.b   d5                | x.Sexp = 0                         \n"
"         lsr.l   d4, d5            | shift x to match y's Sexp          \n"
"         sub.l   d5, d0            | subtract mantissas                 \n"
"         bmi.s   fini              | no overflow ? -> finish            \n"
"                                                                        \n"
"         /* mixed signs mantissa overflow normalization */              \n"
"mnorm1:  move.b  d3, d4            | y.Sexp -> d3                       \n"
"mnorm2:  clr.b   d0                | res.Sexp -> 0                      \n"
"         subq.b  #1, d3            | adjust Sexp                        \n"
"nshift:  add.l   d0, d0            | res <<= 1                          \n"
"         dbmi    d3, nshift        | loop                               \n"
"         eor.b   d3, d4            | test sign                          \n"
"         bge.s   6f                | no underflow ? -> continue         \n"
"         /* return 0 */                                                 \n"
"         moveq   #0, d0            | 0 -> d0                            \n"
"         movem.l (sp)+,d3-d5       | restore registers                  \n"
"         rts                       | done                               \n"
"6:                                                                      \n"
"         move.b  d3, d0            | restore Sexp                       \n"
"         bne.s   7f                | no exp underflow ? -> continue     \n"
"         /* return 0 */                                                 \n"
"         moveq   #0, d0            | 0 -> d0                            \n"
"         movem.l (sp)+,d3-d5       | restore registers                  \n"
"         rts                       | done                               \n"
"7:                                                                      \n"
"         movem.l (sp)+,d3-d5       | restore registers                  \n"
"         rts                       | done                               \n"
"                                                                        \n"
"         /* mixed sign x.exp > y.exp */                                 \n"
"mxgty:   cmp.b   #-24, d4          | y too small to matter?             \n"
"         bgt     5f                | no -> 5f                           \n"
"         /* return x */                                                 \n"
"         move.l  d1, d0            | x -> result                        \n"
"         tst.b   d0                | set ccr for result                 \n"
"         movem.l (sp)+, d3-d5      | restore registers                  \n"
"         rts                       | done                               \n"
"5:                                                                      \n"
"         neg.b   d4                | positive exp difference            \n"
"         move.l  d0, d5            | y -> d5                            \n"
"         move.l  d1, d0            | x -> d0                            \n"
"         move.b  #0x80, d0         | trigger carry (rounding)           \n"
"         bra.s   mxadd             | -> mixed sign mantissa addition    \n"
"                                                                        \n"
"         /* mixed sign x.exp == y.exp */                                \n"
"mxeqy:   move.b  d0, d4            | save y.Sexp -> d4                  \n"
"         exg     d4, d3            | exchange y.Sexp with x.Sexp        \n"
"         move.b  d1, d0            | x.Sexp -> d0                       \n"
"         sub.l   d1, d0            | subtract mantissas                 \n"
"         bne.s   8f                | not equal ? -> continue            \n"
"         /* return 0 */                                                 \n"
"         moveq   #0, d0            | 0 -> d0                            \n"
"         movem.l (sp)+,d3-d5       | restore registers                  \n"
"         rts                       | done                               \n"
"8:                                                                      \n"
"         bpl.s   mnorm1            | positive? -> normalize             \n"
"         neg.l   d0                | invert sign                        \n"
"         move.b  d4, d3            | restore y.Sexp->d3                 \n"
"         bra.s   mnorm2            | -> normalize                       \n"
);

FLOAT mathffp_SPSub ( register struct Library *MathBase __asm("a6"),
                               register FLOAT           y        __asm("d1"),
                               register FLOAT           x        __asm("d0"));

/* The autodoc: "subtracts the first argument from the second", i.e.
 * z = d0 - d1 (reference-verified on AmigaOS 3.1, Phase 220).
 * x + (-y); SPAdd leaves the condition codes of the result. */
asm(
"_mathffp_SPSub:\n"
"    move.l  d1, -(sp)       | d1 is kept (1.3 and 3.1)\n"
"    tst.b   d1              | FFP zero has no sign\n"
"    beq.s   1f\n"
"    eori.b  #0x80, d1       | -y\n"
"1:  jsr     _mathffp_SPAdd\n"
"    movem.l (sp)+, d1       | keeps the ccr\n"
"    rts\n"
);

FLOAT mathffp_SPMul ( register struct Library *MathBase __asm("a6"),
                               register FLOAT           x        __asm("d1"),
                               register FLOAT           y        __asm("d0"));

/*
 * Reference-verified (Kickstart 34.5 and 40.68 return the same bits): the
 * upper 32 bits of the significands' product, rounded once to 24 bits. An
 * exponent that is too large before normalization is an overflow even when
 * normalization would bring it back into range.
 * SPSub, SPMul and SPDiv keep d1 on both: assembler programs divide a whole
 * matrix row by the d1 they loaded once (AMICUS "Solve"; FFPRegs test).
 */
asm(
"_mathffp_SPMul:\n"
"    movem.l d1-d5, -(sp)\n"
"    move.b  d0, d4\n"
"    beq.s   ffp_ret0\n"
"    move.b  d1, d5\n"
"    beq.s   ffp_ret0\n"
"    eor.b   d5, d4          | sign of the result -> d4\n"
"    and.w   #0x80, d4\n"
"    moveq   #127, d3        | exponent of the result -> d5 (word)\n"
"    and.w   d3, d5\n"
"    and.w   d0, d3\n"
"    add.w   d3, d5\n"
"    sub.w   #64, d5\n"
"    cmp.w   #127, d5\n"
"    bgt.s   ffp_ovf\n"
"    clr.b   d0\n"
"    clr.b   d1\n"
"    move.l  d0, d2\n"
"    swap    d2\n"
"    mulu.w  d1, d2          | y.hi * x.lo\n"
"    move.w  d1, d3\n"
"    mulu.w  d0, d3          | x.lo * y.lo\n"
"    clr.w   d3\n"
"    swap    d3\n"
"    add.l   d3, d2          | cannot carry\n"
"    move.l  d1, d3\n"
"    swap    d3\n"
"    mulu.w  d0, d3          | x.hi * y.lo\n"
"    add.l   d3, d2\n"
"    clr.w   d2              | leaves X\n"
"    addx.w  d2, d2          | carry of the sum\n"
"    swap    d2              | sum >> 16\n"
"    swap    d0\n"
"    swap    d1\n"
"    mulu.w  d1, d0          | x.hi * y.hi\n"
"    add.l   d2, d0\n"
"    bmi.s   ffp_round\n"
"    subq.w  #1, d5          | normalize\n"
"    add.l   #0x40, d0\n"
"    add.l   d0, d0\n"
"    bra.s   ffp_carry\n"
"    /* common end of SPMul and SPDiv: d0 significand with bit 31 set,\n"
"     * d4 sign, d5 exponent; d1-d5 on the stack */\n"
"ffp_round:\n"
"    add.l   #0x80, d0\n"
"ffp_carry:\n"
"    bcc.s   1f\n"
"    roxr.l  #1, d0\n"
"    addq.w  #1, d5\n"
"1:  tst.w   d5\n"
"    blt.s   ffp_ret0\n"
"    or.b    d5, d4          | 0x80 (negative, exponent 0) is returned\n"
"    beq.s   ffp_ret0\n"
"    move.b  d4, d0          | sets the ccr, as movem keeps it\n"
"    movem.l (sp)+, d1-d5\n"
"    rts\n"
"ffp_ret0:\n"
"    moveq   #0, d0\n"
"    movem.l (sp)+, d1-d5\n"
"    rts\n"
"ffp_ovf:\n"
"    or.b    #0x7f, d4\n"
"    moveq   #-1, d0\n"
"    move.b  d4, d0\n"
"    ori     #0x02, ccr      | overflow\n"
"    movem.l (sp)+, d1-d5\n"
"    rts\n"
);

FLOAT mathffp_SPDiv ( register struct Library * MathBase  __asm("a6"),
                               register FLOAT            fdivisor  __asm("d1"),
                               register FLOAT            fdividend __asm("d0"));


/*
 * A long division with two 16 bit quotient digits, then one rounding step.
 * Results of Kickstart 34.5 and 40.68 (same bits) show that the second digit
 * is the upper word of the remainder divided by the upper word of the
 * divisor, without a correction: the quotient is up to two units of 2^-32
 * off, which decides some results close to a half.
 */
asm(
"_mathffp_SPDiv:\n"
"    tst.b   d1              | divisor zero ?\n"
"    bne.s   1f\n"
"    divu.w  #0, d0          | trigger exception\n"
"    tst.b   d1              | is d1 fixed now?\n"
"    bne.s   1f\n"
"    or.l    #0xffffff7f, d0 | min/max ffp\n"
"    tst.b   d0\n"
"    ori     #0x02, ccr      | overflow\n"
"    rts\n"
"1:  movem.l d1-d5, -(sp)\n"
"    move.b  d0, d4\n"
"    beq     ffp_ret0\n"
"    eor.b   d1, d4          | sign of the result -> d4\n"
"    and.w   #0x80, d4\n"
"    moveq   #127, d5        | exponent of the result -> d5 (word)\n"
"    move.w  d5, d3\n"
"    and.w   d0, d5\n"
"    and.w   d1, d3\n"
"    sub.w   d3, d5\n"
"    add.w   #64, d5\n"
"    blt     ffp_ret0\n"
"    cmp.w   #127, d5\n"
"    bgt     ffp_ovf\n"
"    move.b  d1, d3\n"
"    clr.b   d0\n"
"    clr.b   d1\n"
"    cmp.l   d1, d0          | make the dividend N < the divisor D\n"
"    bcs.s   2f\n"
"    lsr.l   #1, d0\n"
"    addq.w  #1, d5\n"
"    cmp.w   #127, d5\n"
"    ble.s   2f\n"
"    move.b  d3, d4          | this overflow has the sign of the divisor\n"
"    bra     ffp_ovf\n"
"2:  move.l  d1, d2\n"
"    swap    d2              | D.hi\n"
"    move.l  d0, d3\n"
"    swap    d3              | N.hi\n"
"    cmp.w   d2, d3\n"
"    bcs.s   3f\n"
"    /* N.hi == D.hi: first digit 0xffff, N<<16 - 0xffff*D = D - (D-N)<<16 */\n"
"    move.w  d1, d3\n"
"    sub.w   d0, d3\n"
"    swap    d3\n"
"    clr.w   d3\n"
"    neg.l   d3\n"
"    add.l   d1, d3          | carry: not negative\n"
"    scs     d0\n"
"    ext.w   d0              | 0xffff or 0\n"
"    bne.s   6f\n"
"    moveq   #-1, d0\n"
"    bra.s   5f\n"
"3:  divu.w  d2, d0          | first digit, N.hi:N.lo / D.hi\n"
"    move.l  d0, d3\n"
"    clr.w   d3              | remainder << 16\n"
"    move.w  d0, d2\n"
"    mulu.w  d1, d2          | digit * D.lo\n"
"    sub.l   d2, d3\n"
"    bcc.s   6f\n"
"5:  subq.w  #1, d0          | digit too large\n"
"    add.l   d1, d3\n"
"    bcc.s   5b\n"
"6:  swap    d0\n"
"    clr.w   d0              | first digit << 16\n"
"    move.l  d1, d2\n"
"    swap    d2              | D.hi\n"
"    clr.w   d3              | upper word of the remainder only\n"
"    swap    d3\n"
"    cmp.w   d2, d3\n"
"    bcs.s   7f\n"
"    add.l   #0x10000, d0    | equal: the second digit carries\n"
"    bra     ffp_round\n"
"7:  swap    d3\n"
"    divu.w  d2, d3          | second digit\n"
"    move.w  d3, d0\n"
"    bra     ffp_round\n"
);

FLOAT mathffp_SPFloor ( register struct Library *MathBase __asm("a6"),
                                  register FLOAT           x        __asm("d0"));
;
asm(
"_mathffp_SPFloor:\n"
"    move.l  d1, -(sp)\n"
"    move.l  d0, d1          | d1 = ffp input\n"
"    move.l  #5137, d0       | EMU_CALL_FFP_FLOOR\n"
"    .word 0x4afb\n"
"    /* d1 is left as by 1.3 and 3.1 (FFPRegs test): y = x for SPFloor, -x\n"
"     * for SPCeil. y >= 0: the low byte is y's exponent, less 0x41 if\n"
"     * y < 1. y < 0: |y| if it is integral, else 1.0 */\n"
"ffp_int:\n"
"    tst.b   d1\n"
"    bmi.s   2f\n"
"    beq.s   1f\n"
"    cmp.b   #0x41, d1\n"
"    bge.s   1f\n"
"    sub.b   #0x41, d1\n"
"1:  move.b  d1, 3(sp)\n"
"    bra.s   3f\n"
"2:  and.b   #0x7f, d1\n"
"    move.l  d1, (sp)\n"
"    eor.l   d0, d1\n"
"    and.b   #0x7f, d1\n"
"    tst.l   d1\n"
"    beq.s   3f\n"
"    move.l  #0x80000041, (sp)\n"
"3:  tst.b   d0              | ccr of the result\n"
"    movem.l (sp)+, d1       | keeps the ccr\n"
"    rts\n"
);

FLOAT mathffp_SPCeil ( register struct Library * MathBase __asm("a6"),
                                 register FLOAT parm __asm("d0"))
;
asm(
"_mathffp_SPCeil:\n"
"    move.l  d1, -(sp)\n"
"    move.l  d0, d1          | d1 = ffp input\n"
"    move.l  #5138, d0       | EMU_CALL_FFP_CEIL\n"
"    .word 0x4afb\n"
"    tst.b   d1\n"
"    beq.s   ffp_int\n"
"    eori.b  #0x80, d1\n"
"    bra.s   ffp_int\n"
);

struct MyDataInit
{
    UWORD ln_Type_Init     ; UWORD ln_Type_Offset     ; UWORD ln_Type_Content     ;
    UBYTE ln_Name_Init     ; UBYTE ln_Name_Offset     ; ULONG ln_Name_Content     ;
    UWORD lib_Flags_Init   ; UWORD lib_Flags_Offset   ; UWORD lib_Flags_Content   ;
    UWORD lib_Version_Init ; UWORD lib_Version_Offset ; UWORD lib_Version_Content ;
    UWORD lib_Revision_Init; UWORD lib_Revision_Offset; UWORD lib_Revision_Content;
    UBYTE lib_IdString_Init; UBYTE lib_IdString_Offset; ULONG lib_IdString_Content;
    ULONG ENDMARK;
};

extern APTR              __g_lxa_mathffp_FuncTab [];
extern struct MyDataInit __g_lxa_mathffp_DataTab;
extern struct InitTable  __g_lxa_mathffp_InitTab;
extern APTR              __g_lxa_mathffp_EndResident;

static struct Resident __aligned ROMTag =
{                                 //                               offset
    RTC_MATCHWORD,                // UWORD rt_MatchWord;                0
    &ROMTag,                      // struct Resident *rt_MatchTag;      2
    &__g_lxa_mathffp_EndResident, // APTR  rt_EndSkip;                  6
    RTF_AUTOINIT,                 // UBYTE rt_Flags;                    7
    VERSION,                      // UBYTE rt_Version;                  8
    NT_LIBRARY,                   // UBYTE rt_Type;                     9
    0,                            // BYTE  rt_Pri;                     10
    &_g_mathffp_ExLibName[0],     // char  *rt_Name;                   14
    &_g_mathffp_ExLibID[0],       // char  *rt_IdString;               18
    &__g_lxa_mathffp_InitTab      // APTR  rt_Init;                    22
};

APTR __g_lxa_mathffp_EndResident;
struct Resident *__lxa_mathffp_ROMTag = &ROMTag;

struct InitTable __g_lxa_mathffp_InitTab =
{
    (ULONG)               sizeof(struct Library),       // LibBaseSize
    (APTR              *) &__g_lxa_mathffp_FuncTab[0],  // FunctionTable
    (APTR)                &__g_lxa_mathffp_DataTab,     // DataTable
    (APTR)                __g_lxa_mathffp_InitLib       // InitLibFn
};

APTR __g_lxa_mathffp_FuncTab [] =
{
    __g_lxa_mathffp_OpenLib,
    __g_lxa_mathffp_CloseLib,
    __g_lxa_mathffp_ExpungeLib,
    __g_lxa_mathffp_ExtFuncLib,
    mathffp_SPFix,  // offset = -30
    mathffp_SPFlt,  // offset = -36
    mathffp_SPCmp,  // offset = -42
    mathffp_SPTst,  // offset = -48
    mathffp_SPAbs,  // offset = -54
    mathffp_SPNeg,  // offset = -60
    mathffp_SPAdd,  // offset = -66
    mathffp_SPSub,  // offset = -72
    mathffp_SPMul,  // offset = -78
    mathffp_SPDiv,  // offset = -84
    mathffp_SPFloor,// offset = -90
    mathffp_SPCeil, // offset = -96
    (APTR) ((LONG)-1)
};

struct MyDataInit __g_lxa_mathffp_DataTab =
{
    /* ln_Type      */ INITBYTE(OFFSET(Node,         ln_Type),      NT_LIBRARY),
    /* ln_Name      */ 0x80, (UBYTE) (ULONG) OFFSET(Node,    ln_Name), (ULONG) &_g_mathffp_ExLibName[0],
    /* lib_Flags    */ INITBYTE(OFFSET(Library,      lib_Flags),    LIBF_SUMUSED|LIBF_CHANGED),
    /* lib_Version  */ INITWORD(OFFSET(Library,      lib_Version),  VERSION),
    /* lib_Revision */ INITWORD(OFFSET(Library,      lib_Revision), REVISION),
    /* lib_IdString */ 0x80, (UBYTE) (ULONG) OFFSET(Library, lib_IdString), (ULONG) &_g_mathffp_ExLibID[0],
    (ULONG) 0
};
