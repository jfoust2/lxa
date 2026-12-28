/*
 * Probe: the name of a new process - whether CreateProc() and
 * CreateNewProc() copy it, the default one, and the names of the shells
 * that System() and Run start.  Fish 543 ColorCatch leaves its process with
 * a name in a segment that is freed.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

extern struct ExecBase *SysBase;
static char seen[80];
static char *given;
static volatile LONG state;

static void child(void)
{
    struct Task *me = FindTask(NULL);
    char *n = me->tc_Node.ln_Name;

    while (!state)
        Delay(1);
    strncpy(seen, n ? n : "(null)", 79);
    seen[78] = n == given;
    state = 2;
}

static void result(const char *what, struct Process *p)
{
    if (p)
        strcpy(given, "changed");
    state = 1;
    while (p && state != 2)
        Delay(1);
    probe_s(what); probe_s(": "); probe_s(p ? seen : "none"); probe_s(seen[78] ? ", not copied\n" : "\n");
    state = 0;
    seen[78] = 0;
}

int main(int argc, char **argv)
{
    static char buf[80];
    static struct { ULONG len; BPTR next; UWORD jmp; APTR to; } __attribute__((packed, aligned(4))) seg = { 16, 0, 0x4ef9, NULL };
    struct TagItem none[] = { { SYS_Input, 0 }, { SYS_Output, 0 }, { SYS_Asynch, TRUE }, { TAG_DONE, 0 } };
    struct MsgPort *port;
    BPTR f;
    LONG n;

    if (argc > 1) {
        /* started by a shell: leave our name in a file */
        char *name = FindTask(NULL)->tc_Node.ln_Name;

        f = Open((STRPTR)argv[1], MODE_NEWFILE);
        Write(f, name ? name : "(null)", name ? strlen(name) : 6);
        Close(f);
        return 0;
    }
    given = buf;
    seg.to = (APTR)child;
    CacheClearU();

    strcpy(buf, "first name");
    port = CreateProc((STRPTR)buf, 0, (BPTR)((ULONG)&seg.next >> 2), 4096);
    result("CreateProc", port ? (struct Process *)((char *)port - sizeof(struct Task)) : NULL);
    strcpy(buf, "second name");
    result("CreateNewProc", CreateNewProcTags(NP_Entry, (ULONG)child, NP_Name, (ULONG)buf, NP_StackSize, 4096, TAG_DONE));
    strcpy(buf, "third name");
    result("CreateNewProc, NP_CopyVars", CreateNewProcTags(NP_Entry, (ULONG)child, NP_Name, (ULONG)buf, NP_StackSize, 4096, NP_CopyVars, FALSE, TAG_DONE));
    result("no name", CreateNewProcTags(NP_Entry, (ULONG)child, NP_StackSize, 4096, TAG_DONE));
    result("a CLI", CreateNewProcTags(NP_Entry, (ULONG)child, NP_Cli, TRUE, NP_StackSize, 4096, TAG_DONE));

    {
        static char me[128], cmd[200];
        static const char *how[] = { "System, asynchronous", "System", "Run" };
        int i;

        GetProgramName((STRPTR)me, sizeof(me));
        for (i = 0; i < 3; i++) {
            strcpy(cmd, i == 2 ? "Run >NIL: " : "");
            strcat(cmd, me); strcat(cmd, " T:procname");
            DeleteFile("T:procname");
            if (i == 0) {
                none[0].ti_Data = Open("NIL:", MODE_OLDFILE);
                none[1].ti_Data = Open("NIL:", MODE_NEWFILE);
            }
            SystemTagList(cmd, i ? NULL : none);
            Delay(100);
            seen[0] = 0;
            f = Open("T:procname", MODE_OLDFILE);
            if (f) {
                n = Read(f, seen, 70);
                seen[n > 0 ? n : 0] = 0;
                Close(f);
            }
            probe_s(how[i]); probe_s(": "); probe_s(seen); probe_ch('\n');
        }
        DeleteFile("T:procname");
    }
    probe_flush();
    return 0;
}
