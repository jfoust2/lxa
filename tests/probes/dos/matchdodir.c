/*
 * Probe: MatchFirst() without wildcards on a directory, then APF_DODIR: the
 * walk every "du" and "dir all" does (Fish 701 Du found nothing), on an
 * assign, a volume root, a directory and a file, and with wildcards.
 */
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosasl.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

static UBYTE mem[sizeof(struct AnchorPath) + 256 + 4];

static void file(const char *n)
{
    BPTR f = Open((STRPTR)n, MODE_NEWFILE);
    if (f) { Write(f, (APTR)"abc", 3); Close(f); }
}
static void dir(const char *n)
{
    BPTR l = CreateDir((STRPTR)n);
    if (l) UnLock(l);
}

/* entries of one level come in any order: print them sorted by ap_Buf */
static void walk(const char *pat, WORD wild)
{
    static char lines[40][64];
    struct AnchorPath *ap = (struct AnchorPath *)(((ULONG)mem + 3) & ~3);
    LONG err, i, n = 0;
    UBYTE *p = (UBYTE *)ap;

    for (i = 0; i < (LONG)(sizeof(struct AnchorPath) + 250); i++) p[i] = 0;
    ap->ap_Strlen = 128;
    P_SECTION(pat);
    for (err = MatchFirst((STRPTR)pat, ap); !err && n < 40; err = MatchNext(ap)) {
        char *d = lines[n++], *s = (char *)ap->ap_Buf;
        LONG k = 0;
        while (*s && k < 40) d[k++] = *s++;
        d[k++] = ' '; d[k++] = '[';
        for (s = (char *)ap->ap_Info.fib_FileName; *s && k < 56; ) d[k++] = *s++;
        d[k++] = ']';
        d[k++] = ap->ap_Info.fib_DirEntryType > 0 ? 'D' : 'F';
        if (ap->ap_Flags & APF_DIDDIR) d[k++] = '<';
        else if (ap->ap_Info.fib_DirEntryType > 0) { ap->ap_Flags |= APF_DODIR; d[k++] = '>'; }
        if (ap->ap_Flags & APF_DirChanged) d[k++] = 'c';
        d[k] = 0;
        ap->ap_Flags &= ~APF_DIDDIR;
    }
    MatchEnd(ap);
    (void)wild;
    for (i = 0; i < n; i++) { probe_s("  "); probe_s(lines[i]); probe_ch('\n'); }
    probe_s("  end "); probe_dec(err); probe_ch('\n');
}

int main(void)
{
    dir("T:mdd"); dir("T:mdd/sub"); dir("T:mdd/sub/deep"); dir("T:mdd2"); file("T:mdd/sub/deep/x"); file("T:mdd2/one");
    AssignLock((STRPTR)"MDA", Lock((STRPTR)"T:mdd2", SHARED_LOCK));
    AssignLock((STRPTR)"MDB", Lock((STRPTR)"T:mdd", SHARED_LOCK));
    walk("T:mdd", 0);
    walk("MDA:", 0);
    walk("MDB:", 0);
    walk("MDB:sub", 0);
    walk("MDB:sub/", 0);
    walk("MDA:one", 0);
    walk("T:mdd#?/sub", 1);
    walk("MDB:s#?", 1);
    CurrentDir(Lock((STRPTR)"T:mdd", SHARED_LOCK));
    walk("", 0);
    walk("sub", 0);
    return 0;
}
