/*
 * Probe: the names a CLI keeps: SetProgramName(), SetPrompt(),
 * SetCurrentDirName(), SetProgramDir() and their Get calls, with long names
 * and short buffers (3.1 keeps 58 characters of a prompt and 78 of a
 * directory name, lxa more); SelectOutput(), SelectInput().
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static char lng[300], buf[300], keep[300];

static void r(const char *t, LONG v)
{
    LONG e = IoErr();

    probe_s(t);
    probe_s(": ");
    probe_dec(v);
    if (!v) { probe_s(", IoErr "); probe_dec(e); }
    probe_ch('\n');
    SetIoErr(0);
}

static void b(LONG k)
{
    int i;

    for (i = 0; buf[i]; i++)
        ;
    probe_s("  ");
    probe_dec(i);
    probe_ch(' ');
    if (k) buf[k] = 0;
    probe_s(buf);
    probe_ch('\n');
    for (i = 0; i < 300; i++) buf[i] = 0;
    SetIoErr(0);
}

int main(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    BPTR o, l;
    int i;

    for (i = 0; i < 299; i++) lng[i] = 'a' + i % 26;
    SetIoErr(0);
    r("GetProgramName", GetProgramName((STRPTR)keep, 300));
    r("SetProgramName", SetProgramName((STRPTR)"probe-name"));
    r("GetProgramName", GetProgramName((STRPTR)buf, 300)); b(0);
    r("GetProgramName 5", GetProgramName((STRPTR)buf, 5)); b(0);
    r("GetProgramName 10", GetProgramName((STRPTR)buf, 10)); b(0);
    r("GetProgramName 11", GetProgramName((STRPTR)buf, 11)); b(0);
    lng[100] = 0;
    r("SetProgramName 100", SetProgramName((STRPTR)lng));
    r("GetProgramName", GetProgramName((STRPTR)buf, 300)); b(12);
    r("SetProgramName empty", SetProgramName((STRPTR)""));
    r("GetProgramName", GetProgramName((STRPTR)buf, 300)); b(0);
    SetProgramName((STRPTR)keep);

    r("GetPrompt", GetPrompt((STRPTR)keep, 300));
    r("SetPrompt", SetPrompt((STRPTR)"%N.%S> "));
    r("GetPrompt", GetPrompt((STRPTR)buf, 300)); b(0);
    r("GetPrompt 4", GetPrompt((STRPTR)buf, 4)); b(0);
    r("SetPrompt 100", SetPrompt((STRPTR)lng));
    SetPrompt((STRPTR)keep);

    r("GetCurrentDirName", GetCurrentDirName((STRPTR)keep, 300));
    r("SetCurrentDirName", SetCurrentDirName((STRPTR)"some:where"));
    r("GetCurrentDirName", GetCurrentDirName((STRPTR)buf, 300)); b(0);
    r("GetCurrentDirName 4", GetCurrentDirName((STRPTR)buf, 4)); b(0);
    r("SetCurrentDirName 100", SetCurrentDirName((STRPTR)lng));
    SetCurrentDirName((STRPTR)keep);

    l = GetProgramDir();
    r("GetProgramDir", l != 0);
    r("SetProgramDir", SetProgramDir(0) == l);
    r("GetProgramDir", GetProgramDir() != 0);
    r("SetProgramDir", SetProgramDir(l) != 0);

    o = Output();
    r("SelectOutput 0", SelectOutput(0) == o);
    i = PutStr((STRPTR)"nowhere\n");
    r("SelectOutput", SelectOutput(o) != 0);
    probe_s("PutStr without output: "); probe_dec(i); probe_ch('\n');
    o = Input();
    r("SelectInput 0", SelectInput(0) == o);
    r("SelectInput", SelectInput(o) != 0);

    /* a process without a CLI */
    {
        BPTR cli = me->pr_CLI;
        LONG v[4], e[4];

        me->pr_CLI = 0;
        SetIoErr(0); v[0] = SetProgramName((STRPTR)"x"); e[0] = IoErr();
        SetIoErr(0); v[1] = GetProgramName((STRPTR)buf, 300); e[1] = IoErr();
        SetIoErr(0); v[2] = SetPrompt((STRPTR)"x"); e[2] = IoErr();
        SetIoErr(0); v[3] = GetCurrentDirName((STRPTR)buf, 300); e[3] = IoErr();
        me->pr_CLI = cli;
        probe_s("without a CLI:");
        for (i = 0; i < 4; i++) { probe_ch(' '); probe_dec(v[i]); probe_ch('/'); probe_dec(e[i]); }
        probe_ch('\n');
    }
    return 0;
}
