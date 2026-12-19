/*
 * amiga_ieee.c - bit-exact arithmetic of mathieeedoubbas.library
 * and IEEEDPTieee()
 *
 * The rules were derived from results of Kickstart 34.5 and 40.68 (the latter
 * on a 68040), which are the same bits:
 *   add, sub   one guard bit below the significand, the rest is cut off
 *   div        cut off, but the last 16 bit digit of the quotient can be one
 *              too large, see amiga_ieeedp_div()
 *   mul        16 bit digits of the significands shifted left by 7; what the
 *              lower partial products lose is described at dp_mul_significand()
 *   to single  cut off
 */
#include "amiga_ieee.h"

#define DP_SIGN 0x8000000000000000ULL
#define DP_INF  0x7ff0000000000000ULL
#define DP_MAX  0x7fefffffffffffffULL /* overflow does not give infinity */
#define DP_HIDE 0x0010000000000000ULL
#define DP_MANT 0x000fffffffffffffULL
#define DP_NAN_OP 0x7ff1000000000000ULL /* invalid operation */
#define DP_NAN    0x7ff3000000000000ULL /* an operand is not a number */

static int dp_exp(uint64_t a) { return (int)(a >> 52) & 2047; }

static int dp_is_nan(uint64_t a) { return (a & ~DP_SIGN) > DP_INF; }

/* significand with the leading bit at bit 52, also for denormalized numbers */
static uint64_t dp_normal(uint64_t a, int *e)
{
    uint64_t m = a & DP_MANT;

    *e = dp_exp(a);
    if (*e)
        return m | DP_HIDE;
    *e = 1;
    while (!(m & DP_HIDE))
    {
        m <<= 1;
        (*e)--;
    }
    return m;
}

static uint64_t dp_pack(uint64_t sign, int e, uint64_t sig)
{
    if (e == 2048)                      /* the exponent spills into the sign */
        return (sign ^ DP_SIGN) | (sig & DP_MANT);
    if (e >= 2047)
        return sign | DP_MAX;
    if (e <= 0)
        return sign | (e < -52 ? 0 : sig >> (1 - e));
    return sign | (uint64_t)e << 52 | (sig & DP_MANT);
}

static uint64_t add_significands(uint64_t a, uint64_t b, int shift, int subtract, int sticky, int *e)
{
    uint64_t r;

    a <<= 1;
    b = shift > 63 ? 0 : (b << 1) >> shift;
    if (!b)
        b = sticky;
    r = subtract ? a - b : a + b;
    if (!r)
        return 0;
    if (r >> 54)
    {
        r >>= 1;
        (*e)++;
    }
    while (!(r >> 53))
    {
        r <<= 1;
        (*e)--;
    }
    return r >> 1;
}

uint64_t amiga_ieeedp_add(uint64_t a, uint64_t b)
{
    uint64_t t, sig;
    int e, eb;

    if (dp_is_nan(a) || dp_is_nan(b))
        return DP_NAN;
    if ((a & ~DP_SIGN) < (b & ~DP_SIGN))
    {
        t = a;
        a = b;
        b = t;
    }
    if (dp_exp(a) == 2047)
        return dp_exp(b) == 2047 && ((a ^ b) & DP_SIGN) ? DP_NAN_OP : a;
    if (!(a & ~DP_SIGN))
        return a & b;
    if (!(b & ~DP_SIGN))
        return a;
    sig = dp_normal(a, &e);
    t = dp_normal(b, &eb);
    /* an operand too small to count still takes one off a difference, unless its high long word is 0 */
    sig = add_significands(sig, t, e - eb, ((a ^ b) & DP_SIGN) != 0, ((b & ~DP_SIGN) >> 32) != 0, &e);
    return sig ? dp_pack(a & DP_SIGN, e, sig) : 0;
}

uint64_t amiga_ieeedp_sub(uint64_t a, uint64_t b)
{
    return amiga_ieeedp_add(a, b ^ DP_SIGN);
}

/*
 * The upper part of the product in units of 2^64, 54 or 55 bits, for
 * significands shifted left by 7. The low words of the products x0*y3 and
 * x3*y0 are added before they are cut off, those of x1*y2 and x2*y1 are cut
 * off one by one, and lower products are ignored. When the low long word of
 * an operand is zero only the lowest product is ignored.
 */
static uint64_t dp_mul_significand(uint64_t a, uint64_t b)
{
    uint64_t x[4], y[4], hi, t;
    int i, j, is_short = !(a & 0xffffffffU) || !(b & 0xffffffffU);

    if (!(a & 0xffffffffU))
    {
        t = a;
        a = b;
        b = t;
    }
    if (is_short)
    {
        /* b has no low long word: digits 0 and 1 of b >> 32 */
        uint64_t h = (b >> 32) << 7;
        uint64_t lo = 0;

        a <<= 7;
        hi = 0;
        for (i = 0; i < 4; i++)
            for (j = 0; j < 2; j++)
            {
                uint64_t p = (a >> (16 * i) & 0xffff) * (h >> (16 * j) & 0xffff);
                int pos = 16 * (i + j);

                if (!pos)
                    continue;
                /* sum in units of 2^32, the rest collects in lo */
                if (pos >= 32)
                    hi += p << (pos - 32);
                else
                    lo += p;            /* position 16 */
            }
        /* a carry out of the long word at position 16 is added 16 bits too low */
        return hi + ((uint32_t)lo >> 16) + (lo >> 32);
    }
    for (i = 0; i < 4; i++)
    {
        x[i] = (a << 7) >> (16 * i) & 0xffff;
        y[i] = (b << 7) >> (16 * i) & 0xffff;
    }
    hi = ((x[0] * y[3] + x[3] * y[0]) >> 16) + (x[1] * y[2] >> 16) + (x[2] * y[1] >> 16);
    hi += x[1] * y[3] + x[2] * y[2] + x[3] * y[1];
    hi += (x[2] * y[3] + x[3] * y[2]) << 16;
    hi += (x[3] * y[3]) << 32;
    return hi;
}

uint64_t amiga_ieeedp_mul(uint64_t a, uint64_t b)
{
    uint64_t sign = (a ^ b) & DP_SIGN, sig;
    int ea, eb, e;

    if (dp_is_nan(a) || dp_is_nan(b))
        return DP_NAN;
    if (dp_exp(a) == 2047 || dp_exp(b) == 2047)
        return (a & ~DP_SIGN) && (b & ~DP_SIGN) ? sign | DP_INF : DP_NAN_OP;
    if (!(a & ~DP_SIGN) || !(b & ~DP_SIGN))
        return sign;
    sig = dp_normal(a, &ea);
    sig = dp_mul_significand(sig, dp_normal(b, &eb));
    e = ea + eb - 1023;
    if (e >= 2048)
        return sign | DP_MAX;
    if (sig >> 55)
    {
        sig >>= 1;
        e++;
    }
    return dp_pack(sign, e, sig >> 2);
}

/*
 * The quotient of the significands is developed as 7 + 16 + 16 + 16 bits. The
 * last digit is the quotient of the leading words, corrected once against the
 * two leading words of the divisor, where up to two corrections are needed.
 */
uint64_t amiga_ieeedp_div(uint64_t a, uint64_t b)
{
    uint64_t sign = (a ^ b) & DP_SIGN, n, d, q, t;
    int ea, eb, e, i;

    if (dp_is_nan(a) || dp_is_nan(b))
        return DP_NAN;
    if (dp_exp(a) == 2047)
        return dp_exp(b) == 2047 ? DP_NAN_OP : sign | DP_INF;
    if (dp_exp(b) == 2047)
        return sign;
    if (!(b & ~DP_SIGN))
        return (a & ~DP_SIGN) ? sign | DP_INF : DP_NAN_OP;
    if (!(a & ~DP_SIGN))
        return sign;
    n = dp_normal(a, &ea);
    d = dp_normal(b, &eb);
    e = ea - eb + 1023;
    n <<= 6;
    q = n / d;
    n %= d;
    for (i = 0; i < 32; i++)
    {
        n <<= 1;
        q <<= 1;
        if (n >= d)
        {
            n -= d;
            q |= 1;
        }
    }
    t = (n >> 21) / (d >> 37);
    if (t * (d >> 21) > n >> 5)
        t--;
    q = (q << 16) + t;                  /* 54 or 55 bits */
    if (!(q >> 54))
    {
        q <<= 1;
        e--;
    }
    return dp_pack(sign, e, q >> 2);
}

uint32_t amiga_ieeedp_to_single(uint64_t a)
{
    uint32_t sign = (uint32_t)(a >> 32) & 0x80000000U;
    int e = dp_exp(a) - 1023 + 127;

    if (!(a & ~DP_SIGN))
        return 0;
    if (e >= 255)
        return sign | 0x7f800000U;  /* the Amiga stops with a TRAPV exception */
    if (e < 0)
        return 0;                       /* never -0 */
    /* e == 0 keeps the mantissa as it is, not as a denormalized number */
    return sign | (uint32_t)e << 23 | (uint32_t)((a & DP_MANT) >> 29);
}
