/*
 * Probe: the other places OpenLibrary() looks for a disk library (see
 * exec/libpath for LIBS: and the current directory): the "libs" drawer of
 * the current directory, the program's home directory (pr_HomeDir,
 * PROGDIR:) and its "libs" drawer.  Project D's "Super" keeps
 * Project_D.library in the libs drawer next to the program.  Each case
 * uses its own copy of a minimal library (name patched), so none is in
 * memory before its case runs.
 */
#include <exec/types.h>
#include <exec/libraries.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <string.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static const UBYTE plib[] = {
  0x00, 0x00, 0x03, 0xf3, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x21,
  0x00, 0x00, 0x03, 0xe9, 0x00, 0x00, 0x00, 0x21, 0x70, 0xff, 0x4e, 0x75,
  0x4a, 0xfc, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x1e, 0x80, 0x01,
  0x09, 0x00, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x00,
  0x00, 0x30, 0x70, 0x32, 0x33, 0x37, 0x70, 0x72, 0x6f, 0x62, 0x65, 0x2e,
  0x6c, 0x69, 0x62, 0x72, 0x61, 0x72, 0x79, 0x00, 0x00, 0x00, 0x00, 0x22,
  0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x54,
  0x00, 0x00, 0x00, 0x6c, 0x00, 0x00, 0x00, 0x74, 0x00, 0x00, 0x00, 0x7c,
  0x00, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff, 0x22, 0x40, 0x23, 0x7c,
  0x00, 0x00, 0x00, 0x1e, 0x00, 0x0a, 0x13, 0x7c, 0x00, 0x09, 0x00, 0x08,
  0x33, 0x7c, 0x00, 0x01, 0x00, 0x14, 0x4e, 0x75, 0x52, 0x6e, 0x00, 0x20,
  0x20, 0x0e, 0x4e, 0x75, 0x53, 0x6e, 0x00, 0x20, 0x70, 0x00, 0x4e, 0x75,
  0x70, 0x00, 0x4e, 0x75, 0x70, 0x00, 0x4e, 0x75, 0x00, 0x00, 0x03, 0xec,
  0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06,
  0x00, 0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00, 0x16,
  0x00, 0x00, 0x00, 0x1a, 0x00, 0x00, 0x00, 0x34, 0x00, 0x00, 0x00, 0x3c,
  0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x44, 0x00, 0x00, 0x00, 0x48,
  0x00, 0x00, 0x00, 0x4c, 0x00, 0x00, 0x00, 0x58, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0xf2
};

static UBYTE buf[sizeof(plib)];

/* write a copy named p237prob<c>.library to path */
static void put(char c, const char *path)
{
    LONG i;
    BPTR fh;

    memcpy(buf, plib, sizeof(plib));
    for (i = 0; i + 9 < (LONG)sizeof(plib); i++)
        if (!memcmp(buf + i, "p237probe", 9))
            buf[i + 8] = c;
    if ((fh = Open((STRPTR)path, MODE_NEWFILE)))
    {
        Write(fh, buf, sizeof(plib));
        Close(fh);
    }
    else
        probe_s("cannot write\n");
}

static void try(const char *what, const char *name)
{
    struct Library *lib = OpenLibrary((STRPTR)name, 0);

    P_NULL(what, lib);
    if (lib)
    {
        CloseLibrary(lib);
        Forbid();
        RemLibrary(lib);
        Permit();
    }
}

static void mk(const char *d)
{
    BPTR l = CreateDir((STRPTR)d);
    if (l) UnLock(l);
}

int main(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR oldwin = me->pr_WindowPtr;
    BPTR oldhome = me->pr_HomeDir;
    BPTR dir, home, old;

    me->pr_WindowPtr = (APTR)-1;
    mk("RAM:lp2"); mk("RAM:lp2/libs"); mk("RAM:lp2/home"); mk("RAM:lp2/home/libs"); mk("RAM:lp2/other");
    put('A', "RAM:lp2/libs/p237probA.library");
    put('B', "RAM:lp2/home/p237probB.library");
    put('C', "RAM:lp2/home/libs/p237probC.library");
    put('D', "RAM:lp2/libs/p237probD.library");
    put('E', "RAM:lp2/other/p237probE.library");

    P_SECTION("OpenLibrary: libs drawer of the current directory, PROGDIR:");
    dir = Lock((STRPTR)"RAM:lp2", ACCESS_READ);
    old = CurrentDir(dir);
    try("in libs/ of the current directory", "p237probA.library");
    try("named libs/x.library from the current directory", "libs/p237probD.library");
    try("named with a full path", "RAM:lp2/other/p237probE.library");
    home = Lock((STRPTR)"RAM:lp2/home", ACCESS_READ);
    me->pr_HomeDir = home;
    try("in the home directory (PROGDIR:)", "p237probB.library");
    try("in libs/ of the home directory", "p237probC.library");
    me->pr_HomeDir = oldhome;
    UnLock(home);
    CurrentDir(old);
    UnLock(dir);
    me->pr_WindowPtr = oldwin;

    DeleteFile((STRPTR)"RAM:lp2/libs/p237probA.library");
    DeleteFile((STRPTR)"RAM:lp2/libs/p237probD.library");
    DeleteFile((STRPTR)"RAM:lp2/home/p237probB.library");
    DeleteFile((STRPTR)"RAM:lp2/home/libs/p237probC.library");
    DeleteFile((STRPTR)"RAM:lp2/other/p237probE.library");
    DeleteFile((STRPTR)"RAM:lp2/home/libs"); DeleteFile((STRPTR)"RAM:lp2/home");
    DeleteFile((STRPTR)"RAM:lp2/libs"); DeleteFile((STRPTR)"RAM:lp2/other"); DeleteFile((STRPTR)"RAM:lp2");
    probe_flush();
    return 0;
}
