/*
 * Probe: a command that ends with Input() or Output() set to 0 (the 1.x
 * BCPL C:Type does: endread() closes the file and selects nothing).  What
 * does RunCommand()'s caller find, and does the next command of the shell
 * get its input, output and argument line?
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static LONG calls, had_in, had_out, args_ok, got, err;

/* the commands: entered by a jump from a small seglist */
static LONG no_input(void)  { calls++; SelectInput(0); return 5; }
static LONG no_output(void) { calls++; SelectOutput(0); return 6; }
static LONG fails(void)     { calls++; return 20; }
static LONG look(void)
{
    LONG v[1] = { 0 };
    struct RDArgs *rd;

    calls++;
    had_in = Input() != 0;
    had_out = Output() != 0;
    args_ok = 0;
    if (had_in && (rd = ReadArgs((STRPTR)"NAME/A", v, NULL)))
    {
        args_ok = ((STRPTR)v[0])[0];
        FreeArgs(rd);
    }
    err = args_ok ? 0 : IoErr();
    return 0;
}

static LONG run(LONG (*f)(void), const char *args, LONG len)
{
    ULONG *seg = AllocVec(20, MEMF_PUBLIC | MEMF_CLEAR);
    LONG r;

    if (!seg)
        return -99;
    ((UWORD *)seg)[2] = 0x4ef9;                     /* jmp f */
    *(ULONG *)((UBYTE *)seg + 6) = (ULONG)f;
    CacheClearU();
    r = RunCommand(MKBADDR(seg), 8192, (STRPTR)args, len);
    FreeVec(seg);
    return r;
}

static void save(const char *name, LONG (*f)(void))
{
    ULONG h[10] = { 0x3f3, 0, 1, 0, 0, 2, 0x3e9, 2, 0, 0 };
    ULONG end = 0x3f2;
    BPTR fh = Open((STRPTR)name, MODE_NEWFILE);

    if (!fh)
        return;
    h[8] = 0x4ef90000 | ((ULONG)f >> 16);
    h[9] = ((ULONG)f << 16) | 0x4e71;
    Write(fh, h, sizeof(h));
    Write(fh, &end, 4);
    Close(fh);
}

static void shell(const char *what, const char *line)
{
    BPTR nil_in = Open((STRPTR)"NIL:", MODE_OLDFILE), nil_out = Open((STRPTR)"NIL:", MODE_NEWFILE);
    struct TagItem t[3] = { { SYS_Input, nil_in }, { SYS_Output, nil_out }, { TAG_END, 0 } };

    calls = had_in = had_out = args_ok = err = 0;
    got = SystemTagList((STRPTR)line, t);
    P_SECTION(what);
    P_LONG("rc", got);
    P_LONG("commands run", calls);
    P_LONG("the last has input", had_in);
    P_LONG("the last has output", had_out);
    P_LONG("first letter of its argument", args_ok);
    P_LONG("ReadArgs error", err);
    Close(nil_in);
    Close(nil_out);
}

int main(void)
{
    BPTR in = Input(), out = Output(), now_in, now_out;
    LONG r;

    r = run(no_input, "x\n", 2);
    now_in = Input();
    SelectInput(in);
    P_LONG("RunCommand", r);
    P_LONG("Input() after it: 0", now_in == 0);
    P_LONG("Input() after it: the caller's", now_in == in);
    r = run(no_output, "x\n", 2);
    now_out = Output();
    SelectOutput(out);
    P_LONG("RunCommand", r);
    P_LONG("Output() after it: 0", now_out == 0);
    P_LONG("Output() after it: the caller's", now_out == out);

    save("T:noin", no_input);
    save("T:noout", no_output);
    save("T:look", look);
    save("T:fails", fails);
    shell("look alone", "T:look word");
    shell("no input, then look", "T:noin\nT:look word");
    shell("no output, then look", "T:noout\nT:look word");
    shell("redirected, no input", "T:noin <NIL: >NIL:\nT:look word");
    shell("redirected, no output", "T:noout <NIL: >NIL:\nT:look word");
    shell("two lines", "T:look word\nT:look word\n");
    shell("an empty line between", "T:look word\n\nT:look word");
    shell("a failing line, then look", "T:fails\nT:look word");
    shell("look, then a failing line", "T:look word\nT:fails");
    shell("FailAt 30 and a failing line, then look", "FailAt 30\nT:fails\nT:look word");
    shell("an unknown command, then look", "T:nothere\nT:look word");
    shell("EndCLI, then look", "EndCLI\nT:look word");
    DeleteFile((STRPTR)"T:fails");
    DeleteFile((STRPTR)"T:noin");
    DeleteFile((STRPTR)"T:noout");
    DeleteFile((STRPTR)"T:look");
    return 0;
}
