/*
 * scriptinput - commands in a command file: Input() is the standard input
 * and never the command file, so a command may seek in it without losing or
 * repeating lines (TDI Modula-2 programs do), and a command gives all its
 * memory back (Aztec C programs mark the bottom of their stack).
 * The expected lines are those of Kickstart 34.5 and 40.68 (both the same).
 * Only V33 calls are used.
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

#define SCRIPT "RAM:scriptinput.go"
#define LOG    "RAM:scriptinput.log"

static const char expected[] =
    "a\n"
    "s std 1 cur 0 tell 0 err 0 end 0 err 0 beg 0 err 0\n"
    "a\n"
    "m\n"
    "a\n";

static char buf[1200];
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

static void seek(const char *name, LONG mode)
{
    LONG r = Seek(Input(), 0, mode);
    num(name, r);
    num(" err ", r == -1 ? IoErr() : 0);
}

static int child(char what)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    struct CommandLineInterface *cli = BADDR(me->pr_CLI);
    BPTR fh;

    len = 0;
    buf[0] = what;
    buf[1] = 0;
    len = 1;
    if (what == 's')
    {
        num(" std ", Input() == cli->cli_StandardInput);
        num(" cur ", Input() == cli->cli_CurrentInput);
        seek(" tell ", OFFSET_CURRENT);
        seek(" end ", OFFSET_END);
        seek(" beg ", OFFSET_BEGINNING);
    }
    if (what == 'm')
    {
        /* Aztec C: sp - 4(sp) + 8 at entry; pr_ReturnAddr is sp + 4 */
        ULONG *size = (ULONG *)me->pr_ReturnAddr;
        *(ULONG *)((UBYTE *)size - 4 - *size + 8) = 0x4d414e58UL;
    }
    add("\n");
    fh = Open((STRPTR)LOG, MODE_OLDFILE);
    if (!fh)
        fh = Open((STRPTR)LOG, MODE_NEWFILE);
    if (!fh)
        return 20;
    Seek(fh, 0, OFFSET_END);
    Write(fh, buf, len);
    Close(fh);
    return 0;
}

static BOOL run(const char *prog, const char *commands)
{
    BPTR fh = Open((STRPTR)SCRIPT, MODE_NEWFILE);

    if (!fh)
        return FALSE;
    len = 0;
    for (; *commands; commands++)
    {
        char c[4] = { ' ', *commands, '\n', 0 };
        add(prog);
        add(c);
    }
    Write(fh, buf, len);
    Close(fh);
    DeleteFile((STRPTR)LOG);
    if (!Execute((STRPTR)"Execute " SCRIPT, 0, Output()))
        return FALSE;
    len = 0;
    fh = Open((STRPTR)LOG, MODE_OLDFILE);
    if (fh)
    {
        len = Read(fh, buf, sizeof(buf) - 1);
        Close(fh);
    }
    buf[len < 0 ? 0 : len] = 0;
    DeleteFile((STRPTR)LOG);
    DeleteFile((STRPTR)SCRIPT);
    return TRUE;
}

int main(int argc, char **argv)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    struct CommandLineInterface *cli = BADDR(me->pr_CLI);
    UBYTE *name;
    static char prog[128];
    LONG before, after;
    int i, rc = 0;

    if (argc > 1)
        return child(argv[1][0]);
    if (!cli)
        return 20;
    name = BADDR(cli->cli_CommandName);
    for (i = 0; i < name[0] && i < 127; i++)
        prog[i] = name[i + 1];

    if (!run(prog, "asama"))
    {
        print("FAIL: cannot run the command file\n");
        return 20;
    }
    for (i = 0; buf[i] == expected[i] && buf[i]; i++) ;
    if (buf[i] != expected[i])
    {
        print("FAIL: lines of the commands:\n");
        print(buf);
        rc = 10;
    }

    run(prog, "a");
    before = AvailMem(MEMF_PUBLIC);
    run(prog, "a");
    run(prog, "mmmm");
    after = AvailMem(MEMF_PUBLIC);
    if (before != after)
    {
        len = 0;
        num("FAIL: memory lost: ", before - after);
        add("\n");
        print(buf);
        rc = 10;
    }
    print(rc ? "FAIL: scriptinput\n" : "PASS: scriptinput\n");
    return rc;
}
