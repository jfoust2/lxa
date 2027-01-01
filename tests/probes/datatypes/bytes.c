/*
 * Probe (Phase 253): which bytes make a file text or binary, how many of
 * them it takes and how far into the file they count.
 */
#include "dtprobe.h"

static UBYTE buf[700];
static int kind(LONG len)
{
    BPTR f = Open((STRPTR)"RAM:k", MODE_NEWFILE), l;
    struct DataType *dt;
    int k = 0;
    Write(f, buf, len); Close(f);
    l = Lock((STRPTR)"RAM:k", ACCESS_READ);
    if ((dt = ObtainDataTypeA(DTST_FILE, (APTR)l, NULL))) { k = dt->dtn_Header->dth_ID == MAKE_ID('a','s','c','i') ? 'a' : 'b'; ReleaseDataType(dt); } else k = '0';
    UnLock(l);
    return k;
}

static void fill(int len) { int i; for (i = 0; i < len; i++) buf[i] = 'a' + i % 26; }

int main(void)
{
    static const WORD sizes[] = { 1, 2, 3, 4, 5, 8, 10, 16, 20, 40, 64, 100, 200, 600 };
    int i, n;
    if (!dt_open()) return 0;
    P_SECTION("one byte of each kind in 20");
    for (i = 0; i < 256; i++) { fill(20); buf[10] = i; probe_ch(kind(20)); if (i % 32 == 31) probe_ch('\n'); }
    P_SECTION("one byte alone");
    for (i = 0; i < 256; i++) { buf[0] = i; probe_ch(kind(1)); if (i % 32 == 31) probe_ch('\n'); }
    P_SECTION("how many control bytes (1, 2, 3 ...) until it is binary");
    for (i = 0; i < 14; i++)
    {
        probe_dec(sizes[i]); probe_s(":");
        for (n = 0; n <= sizes[i] && n < 40; n++) { int k; fill(sizes[i]); for (k = 0; k < n; k++) buf[k] = 1; probe_ch(kind(sizes[i])); }
        probe_ch('\n');
    }
    P_SECTION("how many letters with accents");
    for (i = 0; i < 14; i++)
    {
        probe_dec(sizes[i]); probe_s(":");
        for (n = 0; n <= sizes[i] && n < 66; n++) { int k; fill(sizes[i]); for (k = 0; k < n; k++) buf[k] = 0xe4; probe_ch(kind(sizes[i])); }
        probe_ch('\n');
    }
    for (n = 0; n <= 20; n++) { int k; fill(20); for (k = 0; k < n; k++) buf[19 - k] = 0x9b; probe_ch(kind(20)); }
    probe_ch('\n');
    P_SECTION("a zero at");
    { static const WORD at[] = { 0, 1, 30, 60, 62, 63, 64, 65, 100, 127, 128, 255, 256, 511, 512, 690 };
      for (i = 0; i < 16; i++) { fill(700); buf[at[i]] = 0; probe_dec(at[i]); probe_ch(kind(700)); probe_ch(' '); } probe_ch('\n'); }
    dt_close();
    return 0;
}
