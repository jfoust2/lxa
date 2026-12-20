/*
 * climodule - when a command ends, the CLI unloads the seglist in
 * cli_Module, not the one it loaded.  Self-decrunching programs
 * (PowerPacker, Imploder) free their own hunks and leave the unpacked
 * program there; detaching programs clear it so their code stays.
 * The child here loads a second copy of itself into cli_Module: on
 * Kickstart 34.5 and 40.68 alike the CLI frees that copy and the
 * original seglist stays allocated, so each run loses exactly the size
 * of this program's seglist.  Only V33 calls are used.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <libraries/dosextens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

#define SCRIPT "RAM:climodule.go"

static char buf[300];
static LONG len;

static void add(const char *s)
{
    while (*s && len < (LONG)sizeof(buf) - 1)
        buf[len++] = *s++;
    buf[len] = 0;
}

static void num(const char *name, LONG v)
{
    char b[14];
    int i = 13;
    ULONG u = v < 0 ? -v : v;

    b[i] = 0;
    do { b[--i] = '0' + u % 10; u /= 10; } while (u);
    if (v < 0)
        b[--i] = '-';
    add(name);
    add(b + i);
}

static void print(const char *s)
{
    LONG n = 0;
    while (s[n])
        n++;
    Write(Output(), (APTR)s, n);
}

static const char *own_name(struct CommandLineInterface *cli)
{
    static char prog[128];
    UBYTE *name = BADDR(cli->cli_CommandName);
    int i;

    for (i = 0; i < name[0] && i < 127; i++)
        prog[i] = name[i + 1];
    prog[i] = 0;
    return prog;
}

/* the memory LoadSeg allocated: the size in the longword before each
 * hunk, rounded up to exec's 8-byte allocation granularity */
static LONG seg_size(BPTR seg)
{
    LONG n = 0;

    while (seg)
    {
        ULONG *p = BADDR(seg);
        n += (p[-1] + 7) & ~7;
        seg = *p;
    }
    return n;
}

static BOOL run(const char *prog, int times)
{
    BPTR fh = Open((STRPTR)SCRIPT, MODE_NEWFILE);

    if (!fh)
        return FALSE;
    len = 0;
    while (times--)
    {
        add(prog);
        add(" s\n");
    }
    Write(fh, buf, len);
    Close(fh);
    if (!Execute((STRPTR)"Execute " SCRIPT, 0, Output()))
        return FALSE;
    DeleteFile((STRPTR)SCRIPT);
    return TRUE;
}

int main(int argc, char **argv)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    struct CommandLineInterface *cli = BADDR(me->pr_CLI);
    const char *prog;
    LONG before, after, size;

    if (!cli)
        return 20;
    prog = own_name(cli);

    if (argc > 1)
    {
        /* as a self-decruncher: hand the CLI another seglist */
        BPTR seg = LoadSeg((STRPTR)prog);
        if (!seg)
            return 20;
        cli->cli_Module = seg;
        return 0;
    }

    size = seg_size(cli->cli_Module);
    if (!run(prog, 1))
    {
        print("FAIL: cannot run the command file\n");
        return 20;
    }
    before = AvailMem(MEMF_PUBLIC);
    run(prog, 2);
    after = AvailMem(MEMF_PUBLIC);
    if (before - after != 2 * size)
    {
        len = 0;
        num("FAIL: memory lost: ", before - after);
        num(", expected: ", 2 * size);
        add("\n");
        print(buf);
        print("FAIL: climodule\n");
        return 10;
    }
    print("PASS: climodule\n");
    return 0;
}
