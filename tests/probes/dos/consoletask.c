/*
 * Probe: pr_ConsoleTask of a program started by System() with a CON:
 * window as its input (as a Shell started on a CON: window runs its
 * commands): does it name the CON: handler (the fh_Type of Input()), and
 * does ACTION_DISK_INFO sent to it return the console window in
 * id_VolumeNode?  Also for a process created by CreateNewProc() with
 * NP_Input, with and without NP_ConsoleTask.  Fish 201 Draco "Colours"
 * takes its screen from pr_ConsoleTask's window: lxa left pr_ConsoleTask
 * on another port and the program crashed.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
static BPTR g_out;

static void say(const char *s)
{
    LONG n = 0;
    while (s[n]) n++;
    Write(g_out, (APTR)s, n);
}

static struct MsgPort *g_parent_ct;

static void report(const char *label, BPTR in)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    struct MsgPort *ct = me->pr_ConsoleTask;
    struct FileHandle *fh = in ? (struct FileHandle *)BADDR(in) : NULL;
    struct InfoData *id = AllocMem(sizeof(*id), MEMF_PUBLIC | MEMF_CLEAR);
    struct Screen *wb = LockPubScreen(NULL);

    say(label);
    say(": ConsoleTask ");
    say(!ct ? "NULL" : (fh && ct == fh->fh_Type) ? "= Input() handler" :
        ct == g_parent_ct ? "= parent's" : "other port");
    if (!(fh && ct == fh->fh_Type && ct))
        ;
    else if (id && DoPkt(ct, ACTION_DISK_INFO, MKBADDR(id), 0, 0, 0, 0))
    {
        struct Window *w = (struct Window *)id->id_VolumeNode;
        say(", DISK_INFO window ");
        say(!w ? "NULL" : (w->WScreen == wb) ? "on the Workbench screen" : "elsewhere");
    }
    else
        say(", DISK_INFO fails");
    say("\n");
    if (wb) UnlockPubScreen(NULL, wb);
    if (id) FreeMem(id, sizeof(*id));
}

static volatile LONG g_child_done;
static BPTR g_child_in;
static char g_label[40];

static void child(void)
{
    report(g_label, g_child_in);
    Forbid();
    g_child_done = 1;
}

static void run_child(const char *label, BPTR in, BOOL with_ct)
{
    struct Process *p;
    LONG i;

    for (i = 0; label[i] && i < 39; i++) g_label[i] = label[i];
    g_label[i] = 0;
    g_child_in = in;
    g_child_done = 0;
    if (with_ct)
        p = CreateNewProcTags(NP_Entry, (ULONG)child, NP_Name, (ULONG)"ctchild",
                              NP_Input, in, NP_CloseInput, FALSE, NP_Output, 0,
                              NP_ConsoleTask, (ULONG)((struct FileHandle *)BADDR(in))->fh_Type,
                              TAG_END);
    else
        p = CreateNewProcTags(NP_Entry, (ULONG)child, NP_Name, (ULONG)"ctchild",
                              NP_Input, in, NP_CloseInput, FALSE, NP_Output, 0, TAG_END);
    for (i = 0; p && !g_child_done && i < 250; i++)
        Delay(2);
}

int main(int argc, char **argv)
{
    IntuitionBase = OpenLibrary("intuition.library", 37);
    if (!IntuitionBase) return 20;

    if (argc > 3)
    {
        /* the System() child: report to the file the parent named */
        g_out = Open(argv[1], MODE_READWRITE);
        if (!g_out) return 20;
        Seek(g_out, 0, OFFSET_END);
        {
            /* the parent's console task, passed in hex */
            const char *h = argv[2];
            ULONG v = 0;
            while (*h)
            {
                v <<= 4;
                v |= (*h >= 'a') ? *h - 'a' + 10 : *h - '0';
                h++;
            }
            g_parent_ct = (struct MsgPort *)v;
        }
        report(argv[3][0] == 'c' ? "System() with SYS_Input CON:" : "System() with SYS_Input a file",
               Input());
        Close(g_out);
    }
    else
    {
        BPTR con = Open("CON:0/12/400/80/ct", MODE_NEWFILE);
        LONG rc;

        if (!con) return 20;
        g_out = Open("RAM:ct.out", MODE_NEWFILE);
        Close(g_out);
        {
            static char cmd[160];
            static const char hex[] = "0123456789abcdef";
            ULONG v = (ULONG)((struct Process *)FindTask(NULL))->pr_ConsoleTask;
            char *c = cmd;
            const char *pre = " RAM:ct.out ";
            BPTR f;
            LONG i;

            g_parent_ct = (struct MsgPort *)v;
            /* this program again, by its full path */
            {
                static char name[40], dir[100];
                const char *n;
                if (!GetProgramName((STRPTR)name, sizeof(name)) ||
                    !NameFromLock(GetProgramDir(), (STRPTR)dir, sizeof(dir)) ||
                    !AddPart((STRPTR)dir, FilePart((STRPTR)name), sizeof(dir)))
                    return 20;
                for (n = dir; *n; n++) *c++ = *n;
            }
            while (*pre) *c++ = *pre++;
            for (i = 7; i >= 0; i--) *c++ = hex[(v >> (i * 4)) & 15];
            *c++ = ' '; *c++ = 'c'; *c = 0;
            rc = SystemTags(cmd, SYS_Input, con, SYS_Output, 0, NP_CloseInput, FALSE, TAG_END);
            if (rc != 0) { g_out = Open("RAM:ct.out", MODE_READWRITE); Seek(g_out, 0, OFFSET_END); say("System() failed\n"); Close(g_out); }
            f = Open("RAM:ctin", MODE_NEWFILE);
            if (f) { Write(f, "\n", 1); Close(f); }
            f = Open("RAM:ctin", MODE_OLDFILE);
            c[-1] = 'f';
            rc = SystemTags(cmd, SYS_Input, f, SYS_Output, 0, TAG_END);
            if (f) Close(f);
        }
        g_out = Open("RAM:ct.out", MODE_READWRITE);
        Seek(g_out, 0, OFFSET_END);
        run_child("CreateNewProc NP_Input CON:", con, FALSE);
        run_child("CreateNewProc NP_Input + NP_ConsoleTask", con, TRUE);
        Close(g_out);
        Close(con);
        {
            BPTR f = Open("RAM:ct.out", MODE_OLDFILE);
            char buf[600];
            LONG n = f ? Read(f, buf, sizeof(buf)) : 0;
            if (n > 0) Write(Output(), buf, n);
            if (f) Close(f);
        }
    }
    CloseLibrary(IntuitionBase);
    return 0;
}
