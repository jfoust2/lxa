/*
 * Probe: the buffer fields of a FileHandle (fh_Buf, fh_Pos, fh_End).  Old
 * programs start other programs without RunCommand(): Aztec C's fexecv()
 * (make, and every program that uses it) copies the argument line into
 * the buffer of pr_CIS, sets fh_Pos and fh_End, and jumps into the
 * program.  Where is the buffer, what do the fields hold, and does dos
 * read what a program puts there?
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/stdio.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;

#define F "T:lxaprobe_fhbuf"

/* characters to print: all, or the output so far */
static LONG limit = 12;

static void show(const char *label, BPTR f)
{
    struct FileHandle *fh = (struct FileHandle *)BADDR(f);
    UBYTE *b = (UBYTE *)BADDR(fh->fh_Buf);
    LONG i;

    probe_s(label);
    probe_s(fh->fh_Buf ? ": buffer" : ": none");
    probe_s(", pos ");
    probe_dec(fh->fh_Pos);
    probe_s(", end ");
    probe_dec(fh->fh_End);
    if (fh->fh_Buf && fh->fh_End > 0) {
        probe_s(" \"");
        for (i = 0; i < fh->fh_End && i < limit; i++)
            probe_ch(b[i] >= 32 && b[i] < 127 ? b[i] : '.');
        probe_ch('"');
    }
    probe_ch('\n');
}

static void put(BPTR f, const char *s)
{
    struct FileHandle *fh = (struct FileHandle *)BADDR(f);
    UBYTE *b = (UBYTE *)BADDR(fh->fh_Buf);
    LONG n = 0;

    if (!fh->fh_Buf) {
        probe_s("no buffer\n");
        return;
    }
    while (s[n]) {
        b[n] = s[n];
        n++;
    }
    fh->fh_Pos = 0;
    fh->fh_End = n;
}

static void args(const char *label)
{
    LONG v[2] = { 0, 0 };
    struct RDArgs *rd = ReadArgs((STRPTR)"A,B", v, NULL);

    probe_s(label);
    if (!rd) {
        probe_s(": failed ");
        probe_dec(IoErr());
        probe_ch('\n');
        return;
    }
    probe_s(": <");
    probe_s(v[0] ? (char *)v[0] : "-");
    probe_s("> <");
    probe_s(v[1] ? (char *)v[1] : "-");
    probe_s(">\n");
    FreeArgs(rd);
}

static LONG child(void)
{
    show("  child", Input());
    args("  child args");
    if (((struct FileHandle *)BADDR(Input()))->fh_End > 0)
        show("  child after", Input());
    return 0;
}

static LONG quiet(void) { return 0; }

static void run(LONG (*f)(void), const char *a, LONG len)
{
    ULONG *seg = AllocVec(20, MEMF_PUBLIC | MEMF_CLEAR);

    ((UWORD *)seg)[2] = 0x4ef9;                     /* jmp f */
    *(ULONG *)((UBYTE *)seg + 6) = (ULONG)f;
    CacheClearU();
    RunCommand(MKBADDR(seg), 8192, (STRPTR)a, len);
    FreeVec(seg);
}

int main(void)
{
    static UBYTE own[300];
    struct FileHandle *fh;
    BPTR f, old, oldbuf;
    UBYTE t[16];
    LONG i;

    P_SECTION("input of a command");
    show("start", Input());
    P_LONG("FGetC", FGetC(Input()));
    show("after FGetC", Input());
    Flush(Input());
    show("after Flush", Input());

    P_SECTION("a program's own argument line");
    put(Input(), "one two\n");
    args("ReadArgs");
    show("after", Input());
    put(Input(), "abc\n");
    P_LONG("FGetC", FGetC(Input()));
    P_LONG("UnGetC", UnGetC(Input(), -1));
    show("after UnGetC", Input());
    P_LONG("FGetC", FGetC(Input()));
    P_LONG("FGetC", FGetC(Input()));
    fh = (struct FileHandle *)BADDR(Input());
    fh->fh_Pos = 3;
    P_LONG("FGetC at 3", FGetC(Input()));
    show("after", Input());

    P_SECTION("RunCommand");
    run(child, "red green\n", 10);
    show("back", Input());
    put(Input(), "kept line\n");
    run(quiet, "x\n", 2);
    show("back with a line", Input());
    args("ReadArgs");
    put(Input(), "kept line\n");
    run(quiet, "", 0);
    show("back from no arguments", Input());
    put(Input(), "again too\n");
    args("ReadArgs");

    P_SECTION("a file");
    f = Open((STRPTR)F, MODE_NEWFILE);
    show("new", f);
    FPutC(f, 'a');
    limit = 1;
    show("FPutC", f);
    limit = 8;
    FPuts(f, (STRPTR)"bcdefg\n");
    show("FPuts", f);
    Flush(f);
    show("Flush", f);
    limit = 12;
    for (i = 0; i < 300; i++)
        FPutC(f, 'A' + i % 26);
    show("300 FPutC", f);
    Close(f);
    f = Open((STRPTR)F, MODE_OLDFILE);
    show("opened", f);
    Read(f, t, 2);
    show("Read", f);
    P_LONG("FGetC", FGetC(f));
    show("FGetC", f);
    UnGetC(f, -1);
    show("UnGetC", f);
    P_LONG("Seek", Seek(f, 4, OFFSET_BEGINNING));
    show("Seek", f);
    FGets(f, t, 10);
    show("FGets", f);
    Flush(f);
    show("Flush", f);
    P_LONG("position", Seek(f, 0, OFFSET_CURRENT));

    P_SECTION("SetVBuf");
    P_LONG("own buffer", SetVBuf(f, own + (4 - ((ULONG)own & 3)), BUF_FULL, 256));
    show("own", f);
    P_LONG("FGetC", FGetC(f));
    show("FGetC", f);
    fh = (struct FileHandle *)BADDR(f);
    P_BOOL("fh_Buf is own", (UBYTE *)BADDR(fh->fh_Buf) == own + (4 - ((ULONG)own & 3)));
    P_LONG("BUF_NONE", SetVBuf(f, NULL, BUF_NONE, -1));
    show("none", f);
    P_LONG("FGetC", FGetC(f));
    show("FGetC", f);
    Close(f);

    P_SECTION("end of file");
    f = Open((STRPTR)F, MODE_OLDFILE);
    P_LONG("Seek", Seek(f, -2, OFFSET_END));
    FGetC(f);
    P_LONG("FGetC", FGetC(f));
    show("used up", f);
    P_LONG("FGetC", FGetC(f));
    show("end", f);
    P_LONG("UnGetC", UnGetC(f, -1));
    show("UnGetC", f);
    P_LONG("FGetC", FGetC(f));
    Seek(f, 0, OFFSET_BEGINNING);
    FGetC(f);
    P_LONG("UnGetC Z", UnGetC(f, 'Z'));
    show("UnGetC Z", f);
    P_LONG("FGetC", FGetC(f));
    P_LONG("FGetC", FGetC(f));
    Close(f);

    P_SECTION("a buffer of the program");
    f = Open((STRPTR)F, MODE_OLDFILE);
    P_LONG("FGetC", FGetC(f));
    fh = (struct FileHandle *)BADDR(f);
    oldbuf = fh->fh_Buf;
    fh->fh_Buf = MKBADDR(own + (4 - ((ULONG)own & 3)));
    put(f, "xyz");
    P_LONG("FGetC", FGetC(f));
    P_LONG("FGetC", FGetC(f));
    P_LONG("FGetC", FGetC(f));
    show("used up", f);
    fh->fh_Buf = oldbuf;
    Close(f);

    P_SECTION("NIL:");
    f = Open((STRPTR)"NIL:", MODE_OLDFILE);
    show("new", f);
    P_LONG("FGetC", FGetC(f));
    show("FGetC", f);
    old = SelectInput(f);
    run(child, "blue sky\n", 9);
    show("back", f);
    run(child, "", 0);
    show("back", f);
    SelectInput(old);
    Close(f);
    DeleteFile((STRPTR)F);
    return 0;
}
