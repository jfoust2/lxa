/*
 * Probe: iffparse.library calls a program's hooks (stream hook, entry
 * handler) with the program's A4 unchanged.  Programs built with small
 * data (SAS/C, Lattice) keep their data base in A4 and many hooks rely on
 * it: Aladdin 4D 2.1's stream hook called malloc() with lxa's A4 and
 * divided by zero (the ROM is now built with -ffixed-a4).
 */
#include "iffprobe.h"

static struct MemStream ms;
ULONG a4_calls, a4_bad;

/* records whether A4 is the marker, then the usual entry */
__asm__(
    "    .text\n"
    "    .globl _a4hookentry\n"
    "_a4hookentry:\n"
    "    addq.l #1,_a4_calls\n"
    "    cmp.l  #0xA4A4A4A4,a4\n"
    "    beq.s  1f\n"
    "    addq.l #1,_a4_bad\n"
    "1:  jmp    _iffprobe_hookentry\n");
extern ULONG a4hookentry(void);

static ULONG handler(struct Hook *h, APTR obj, APTR msg)
{
    return 0;
}

/* ParseIFF(iff, mode) with A4 = marker */
static LONG parse_a4(struct IFFHandle *iff, LONG mode)
{
    register LONG d0 __asm("d0") = mode;
    register struct IFFHandle *a0 __asm("a0") = iff;
    register struct Library *a1 __asm("a1") = IFFParseBase;
    __asm volatile (
        "move.l a4,-(sp)\n\t"
        "move.l a6,-(sp)\n\t"
        "move.l a1,a6\n\t"
        "move.l #0xA4A4A4A4,a4\n\t"
        "jsr    -42(a6)\n\t"
        "move.l (sp)+,a6\n\t"
        "move.l (sp)+,a4\n\t"
        : "+r"(d0), "+r"(a0), "+r"(a1)
        :
        : "d1", "memory", "cc");
    return d0;
}

int main(void)
{
    struct IFFHandle *iff;
    struct Hook stream, entry;
    LONG rc;

    if (!ip_open())
        return 0;

    ms_reset(&ms);
    ms_id(&ms, ID_FORM); ms_id(&ms, 24); ms_id(&ms, ID_ILBM);
    ms_id(&ms, ID_BMHD); ms_id(&ms, 2); ms_str(&ms, "bm", 2);
    ms_id(&ms, ID_BODY); ms_id(&ms, 2); ms_str(&ms, "bo", 2);
    ms_rewind(&ms);
    ms.quiet = TRUE;

    stream = ip_streamhook;
    stream.h_Entry = (ULONG (*)())a4hookentry;
    ip_inithook(&entry, handler, NULL);
    entry.h_Entry = (ULONG (*)())a4hookentry;

    iff = AllocIFF();
    iff->iff_Stream = (ULONG)&ms;
    InitIFF(iff, IFFF_RSEEK, &stream);
    P_LONG("OpenIFF", OpenIFF(iff, IFFF_READ));
    P_LONG("EntryHandler", EntryHandler(iff, ID_ILBM, ID_BODY, IFFSLI_TOP, &entry, NULL));
    a4_calls = a4_bad = 0;
    rc = parse_a4(iff, IFFPARSE_SCAN);
    P_LONG("ParseIFF", rc);
    P_BOOL("hooks were called", a4_calls > 0);
    P_LONG("hook calls that saw another A4", a4_bad);
    CloseIFF(iff);
    FreeIFF(iff);
    CloseLibrary(IFFParseBase);
    return 0;
}
