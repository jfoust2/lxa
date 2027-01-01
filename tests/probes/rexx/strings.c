/*
 * Probe: the string and number functions of rexxsyslib.library: StcToken,
 * StrcmpN ... ToUpper, CVa2i ... CVx2c, CVs2i, IsSymbol and ErrorMsg, with
 * all their result registers.  Output compared with AmigaOS 3.1.
 */
#include "rexxprobe.h"
#include "rxcall.h"

static char buf[256];

/* a pointer as the offset in the string or buffer it points into */
static void ptr(const char *label, ULONG p, const char *s, int n)
{
    probe_s(label);
    if (!p)
        probe_s("NULL");
    else if (s && p >= (ULONG)s && p <= (ULONG)s + n)
        probe_dec(p - (ULONG)s);
    else
        probe_s("?");
}

static void tokens(const char *s)
{
    int n = str_len(s), k;
    const char *q = s;

    probe_s("StcToken \"");
    probe_s(s);
    probe_s("\"\n");
    for (k = 0; k < 8; k++) {
        rx(L_StcToken, q, 0, 0, 0);
        probe_s("  quote ");
        probe_hex(O_D0, 8);
        probe_s(" length ");
        probe_dec(O_D1);
        ptr(" scan ", O_A0, s, n + 2);
        ptr(" token ", O_A1, s, n + 2);
        probe_ch('\n');
        if (!O_D1 || O_A0 < (ULONG)s || O_A0 > (ULONG)s + n || O_A0 == (ULONG)q)
            break;
        q = (const char *)O_A0;
    }
}

static void cmp(const char *a, const char *b, int n)
{
    probe_s("  \"");
    probe_s(a);
    probe_s("\" \"");
    probe_s(b);
    probe_s("\" ");
    probe_dec(n);
    probe_s(": N ");
    probe_dec(rx(L_StrcmpN, a, b, n, 0));
    probe_s(rx_out[4] & 4 ? " Z" : " -");
    probe_s(" U ");
    probe_dec(rx(L_StrcmpU, a, b, n, 0));
    probe_s(rx_out[4] & 4 ? " Z" : " -");
    probe_ch('\n');
}

static void copy(const char *name, int lvo, const char *s, int n)
{
    int i;
    for (i = 0; i < 24; i++)
        buf[i] = '#';
    buf[24] = 0;
    rx(lvo, buf, s, n, 0);
    probe_s(name);
    probe_s(" \"");
    probe_s(s);
    probe_s("\" ");
    probe_dec(n);
    probe_s(": ");
    probe_hex(O_D0, 8);
    p_hexbuf(" ", (UBYTE *)buf, 12);
}

static void num(const char *s)
{
    rx(L_CVa2i, s, 0, 0, 0);
    probe_s("  CVa2i \"");
    probe_s(s);
    probe_s("\" = ");
    probe_dec(O_D0);
    probe_s(" digits ");
    probe_dec(O_D1);
    /* CVs2i takes a string structure and keeps the result in it */
    {
        UBYTE *a = CreateArgstring((STRPTR)s, str_len(s));
        struct NexxStr *ns = (struct NexxStr *)(a - 8);
        LONG size = ns->ns_Ivalue, k;
        for (k = 0; k < 3; k++) {
            ns->ns_Flags = k == 2 ? 0x9a : k ? 0x46 : 0x80;
            ns->ns_Ivalue = -7;
            rx(L_CVs2i, ns, 0, 0, 0);
            probe_s("  CVs2i error ");
            probe_dec(O_D0);
            if (!O_D0) {
                probe_s(" value ");
                probe_dec(O_D1);
                probe_s(" stored ");
                probe_dec(ns->ns_Ivalue);
            }
            probe_s(" flags ");
            probe_hex(ns->ns_Flags, 2);
        }
        ns->ns_Ivalue = size;
        DeleteArgstring(a);
    }
    probe_ch('\n');
}

static void i2a(const char *name, int lvo, LONG v, int digits)
{
    int i;
    for (i = 0; i < 24; i++)
        buf[i] = '#';
    buf[24] = 0;
    rx(lvo, buf, 0, v, digits);
    probe_s(name);
    probe_ch(' ');
    probe_dec(v);
    probe_ch(' ');
    probe_dec(digits);
    probe_s(": ");
    probe_dec(O_D0);
    ptr(" a0 ", O_A0, buf, 24);
    p_hexbuf(" ", (UBYTE *)buf, 16);
}

static void hexconv(const char *name, int lvo, const char *s, int n, int mode)
{
    int i;
    for (i = 0; i < 24; i++)
        buf[i] = '#';
    rx(lvo, buf, s, mode, n);
    probe_s(name);
    probe_s(" \"");
    probe_s(s);
    probe_s("\" ");
    probe_dec(n);
    probe_s(" mode ");
    probe_dec(mode);
    probe_s(": error ");
    probe_dec(O_D0);
    if (!O_D0) {
        probe_s(" length ");
        probe_dec(O_D1);
        p_hexbuf(" ", (UBYTE *)buf, O_D1 > 24 ? 24 : O_D1);
    } else
        probe_ch('\n');
}

static void arg(const char *label, ULONG a)
{
    P_ARGSTR(label, (UBYTE *)a);
    if (a)
        DeleteArgstring((UBYTE *)a);
}

int main(void)
{
    static const char *const toks[] = {
        "IMAGE_TYPE", "  LOAD  file  1 2", "'a b' c", "\"a b\" c", "'it''s' x", "'open x", "x'y z' w", "a\tb", "a\nb c",
        "", "   ", "'' b", "\"\"", "a,b;c d", "'a'b", "a  ", "a\177b\240c\201d", "\001a\002", NULL
    };
    static const char *const nums[] = {
        "0", "12", "-12", "+12", " 12", "  -12", "12 ", "12a", "a", "", "-", "- 5", "2147483647", "2147483648", "-2147483648",
        "4294967295", "99999999999", "007", "1.5", "1e2", "$10", "\t7",
        "1.0", "12.00", "100e-2", "0.5e1", "1e10", "1e-1", "1e", "1 2", "+ 7", "-0", ".", "1E2 ", NULL
    };
    static const char *const syms[] = {
        "abc", "abc def", "a.b", "a.", "a..b", "a.1", ".5", "5", "5a", "1.5", "1e5", "1e", "1e+5", "1.5E-3", "a+b", "", " a",
        "'x'", "!x", "$a", "@b#", "_u", "a'b", "x-y", ".", "3.", "12.3.4", "a(b)", "?",
        "1e+x", "1e+", "5a+1", ".5e-2", "1ee+5", "a1e+5", "1e+5e+5", ".e+5", "1a2e+5", "1e+5a", "1e*5", "e+5", "1.e-5.2", "a..", "a.b.", "5.", ".a", "..", NULL
    };
    int i;

    RexxSysBase = (struct RxsLib *)OpenLibrary((STRPTR)"rexxsyslib.library", 0);
    if (!RexxSysBase)
        return 20;

    P_SECTION("tokens");
    for (i = 0; toks[i]; i++)
        tokens(toks[i]);

    P_SECTION("compare");
    cmp("abc", "abc", 3);
    cmp("abc", "abd", 3);
    cmp("abd", "abc", 3);
    cmp("abc", "abd", 2);
    cmp("abc", "ABC", 3);
    cmp("ABC", "abc", 3);
    cmp("ab", "abc", 3);
    cmp("abc", "ab", 3);
    cmp("ab", "ab", 5);
    cmp("a\344", "A\304", 2);
    cmp("x", "y", 0);
    cmp("\200", "a", 1);
    {
        UBYTE *a = CreateArgstring((STRPTR)"load", 4), *b = CreateArgstring((STRPTR)"load", 4);
        UBYTE *c = CreateArgstring((STRPTR)"lobc", 4), *d = CreateArgstring((STRPTR)"loads", 5);
        /* CmpString takes string structures */
        P_LONG("CmpString same", rx(L_CmpString, a - 8, b - 8, 0, 0));
        P_LONG("CmpString other", rx(L_CmpString, a - 8, c - 8, 0, 0));
        P_LONG("CmpString longer", rx(L_CmpString, a - 8, d - 8, 0, 0));
        DeleteArgstring(a);
        DeleteArgstring(b);
        DeleteArgstring(c);
        DeleteArgstring(d);
    }

    P_SECTION("copy");
    copy("StrcpyN", L_StrcpyN, "abcdef", 6);
    copy("StrcpyN", L_StrcpyN, "abcdef", 3);
    copy("StrcpyN", L_StrcpyN, "ab", 5);
    copy("StrcpyN", L_StrcpyN, "ab", 0);
    copy("StrcpyN", L_StrcpyN, "\344\344\344", 3);
    copy("StrcpyU", L_StrcpyU, "abCdef", 6);
    copy("StrcpyU", L_StrcpyU, "a1\344\367\377", 5);
    copy("StrcpyU", L_StrcpyU, "ab", 5);
    copy("StrcpyA", L_StrcpyA, "abCdef", 6);
    copy("StrcpyA", L_StrcpyA, "a\344\201", 3);
    for (i = 0; i < 6; i++) {
        int k;
        for (k = 0; k < 8; k++)
            buf[k] = "abcdefgh"[k];
        buf[8] = 0;
        rx(L_StrflipN, buf, 0, i, 0);
        probe_s("StrflipN ");
        probe_dec(i);
        probe_ch(' ');
        probe_s(buf);
        probe_ch('\n');
    }
    P_LONG("Strlen", rx(L_Strlen, "hello", 0, 0, 0));
    P_LONG("Strlen empty", rx(L_Strlen, "", 0, 0, 0));
    for (i = 0; i < 256; i++)
        buf[i] = rx(L_ToUpper, 0, 0, i, 0);
    for (i = 0; i < 256; i += 32)
        p_hexbuf("ToUpper ", (UBYTE *)buf + i, 32);
    P_HEX("ToUpper 0x12345661", rx(L_ToUpper, 0, 0, 0x12345661, 0));

    P_SECTION("numbers");
    for (i = 0; nums[i]; i++)
        num(nums[i]);
    i2a("CVi2a", L_CVi2a, 0, 10);
    i2a("CVi2a", L_CVi2a, 123, 10);
    i2a("CVi2a", L_CVi2a, -123, 10);
    i2a("CVi2a", L_CVi2a, 12345, 3);
    i2a("CVi2a", L_CVi2a, -12345, 3);
    i2a("CVi2a", L_CVi2a, 2147483647, 10);
    i2a("CVi2a", L_CVi2a, 0x80000000, 10);
    i2a("CVi2a", L_CVi2a, 123, 0);
    i2a("CVi2az", L_CVi2az, 0, 4);
    i2a("CVi2az", L_CVi2az, 123, 5);
    i2a("CVi2az", L_CVi2az, -123, 5);
    i2a("CVi2az", L_CVi2az, 12345, 3);
    i2a("CVi2az", L_CVi2az, 7, 10);
    arg("CVi2arg 0", rx(L_CVi2arg, 0, 0, 0, 10));
    arg("CVi2arg 123", rx(L_CVi2arg, 0, 0, 123, 10));
    arg("CVi2arg -123", rx(L_CVi2arg, 0, 0, -123, 10));
    arg("CVi2arg -123456 digits 3", rx(L_CVi2arg, 0, 0, -123456, 3));
    arg("CVi2arg min", rx(L_CVi2arg, 0, 0, 0x80000000, 0));

    P_SECTION("hex");
    /* mode 0: binary digits, -1: hex digits */
    for (i = 0; i >= -1; i--) {
        hexconv("CVc2x", L_CVc2x, "AZ\377", 3, i);
        hexconv("CVc2x", L_CVc2x, "", 0, i);
        hexconv("CVx2c", L_CVx2c, "415a", 4, i);
        hexconv("CVx2c", L_CVx2c, "15a", 3, i);
        hexconv("CVx2c", L_CVx2c, "41 5A", 5, i);
        hexconv("CVx2c", L_CVx2c, "4 5A", 4, i);
        hexconv("CVx2c", L_CVx2c, "0101 0001", 9, i);
        hexconv("CVx2c", L_CVx2c, "101", 3, i);
        hexconv("CVx2c", L_CVx2c, "01000001 1", 10, i);
        hexconv("CVx2c", L_CVx2c, "1 01000001", 10, i);
        hexconv("CVx2c", L_CVx2c, "0100 00", 7, i);
        hexconv("CVx2c", L_CVx2c, "01 2 3", 6, i);
        hexconv("CVx2c", L_CVx2c, "010 23", 6, i);
        hexconv("CVx2c", L_CVx2c, "01  23", 6, i);
        hexconv("CVx2c", L_CVx2c, "4g", 2, i);
        hexconv("CVx2c", L_CVx2c, "", 0, i);
        hexconv("CVx2c", L_CVx2c, " 41", 3, i);
        hexconv("CVx2c", L_CVx2c, "41 ", 3, i);
    }

    P_SECTION("symbols");
    for (i = 0; syms[i]; i++) {
        rx(L_IsSymbol, syms[i], 0, 0, 0);
        probe_s("IsSymbol \"");
        probe_s(syms[i]);
        probe_s("\" ");
        probe_hex(O_D0, 8);
        probe_s(" length ");
        probe_dec(O_D1);
        probe_ch('\n');
    }

    P_SECTION("messages");
    for (i = -1; i <= 52; i++) {
        rx(L_ErrorMsg, 0, 0, i, 0);
        probe_dec(i);
        probe_s(O_D0 ? " yes " : " no ");
        if (O_A0) {
            struct NexxStr *ns = (struct NexxStr *)O_A0;
            probe_dec(ns->ns_Length);
            probe_ch(' ');
            probe_hex(ns->ns_Flags, 2);
            probe_ch(' ');
            probe_s((char *)ns->ns_Buff);
        } else
            probe_s("NULL");
        probe_ch('\n');
    }
    CloseLibrary((struct Library *)RexxSysBase);
    return 0;
}
