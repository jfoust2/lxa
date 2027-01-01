/*
 * Probe: "/" in the middle of a path.  An empty name between two slashes
 * means the parent drawer, so "a//b/f" is "b/f"; above the root of a
 * volume there is nothing.  lxa skipped the empty names and looked for
 * "a/b/f" (reported by the Aladdin 4D port).
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <string.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static int ram = 1;     /* the disk's own path is not printed */

static void drawer(const char *name)
{
    BPTR l = CreateDir((STRPTR)name);
    if (l)
        UnLock(l);
}

static void file(const char *name)
{
    BPTR f = Open((STRPTR)name, MODE_NEWFILE);
    if (f) {
        Write(f, "x", 1);
        Close(f);
    }
}

static void look(const char *name)
{
    char buf[128];
    int i;
    BPTR l = Lock((STRPTR)name, ACCESS_READ), f;

    probe_s("  \"");
    probe_s(name);
    probe_s("\" ");
    if (l) {
        NameFromLock(l, (STRPTR)buf, sizeof(buf));
        for (i = 0; buf[i] && !(buf[i] == 'p' && buf[i + 1] == 'p' && (!buf[i + 2] || buf[i + 2] == '/')); i++)
            ;
        probe_s(ram ? buf : buf[i] ? buf + i : "above pp");
        UnLock(l);
    } else {
        probe_s("- ");
        probe_dec(IoErr());
    }
    f = Open((STRPTR)name, MODE_OLDFILE);
    probe_s(f ? " opens" : " no file");
    if (f)
        Close(f);
    probe_ch('\n');
}

static const char *const names[] = {
    "a//b/f", "a//b//b/f", "a//", "a/", "a/c//", "a/c///", "a/c///b/f", "/", "//", "///", "////",
    "/b/f", "//pp/b/f", "/b/f/", "a/f//b/f", "none//b/f", "a//none", "f//f", "c/", "c//", "c//c//f",
    "RAM:pp/a//b/f", "RAM:/", "RAM://", "RAM:/pp", "RAM:pp//", "RAM:pp///", "RAM:pp//pp/b/f",
    "PPA:/b/f", "PPA:/", "PPA:///", "PPA:c//f", "", NULL
};

static void tree(const char *dir)
{
    BPTR l, old;

    drawer(dir);
    l = Lock((STRPTR)dir, ACCESS_READ);
    old = CurrentDir(l);
    drawer("a");
    drawer("a/c");
    drawer("b");
    file("b/f");
    file("a/f");
    UnLock(CurrentDir(old));
}

static void all(const char *dir)
{
    BPTR l = Lock((STRPTR)dir, ACCESS_READ), old;
    int i;

    probe_s("in ");
    probe_s(dir);
    probe_ch('\n');
    if (!l)
        return;
    old = CurrentDir(l);
    for (i = 0; names[i]; i++)
        /* how far the drawer is from the root depends on the place */
        if (ram || (!strchr(names[i], ':') && strncmp(names[i], "//", 2)))
            look(names[i]);
    UnLock(CurrentDir(old));
}

int main(void)
{
    BPTR f;

    tree("RAM:pp");
    AssignLock((STRPTR)"PPA", Lock((STRPTR)"RAM:pp/a", ACCESS_READ));
    all("RAM:pp");
    all("RAM:pp/a");
    all("RAM:");

    f = Open((STRPTR)"RAM:pp/a//new", MODE_NEWFILE);
    probe_s(f ? "created " : "not created ");
    if (f)
        Close(f);
    look("RAM:pp/new");
    probe_s("Rename ");
    probe_dec(Rename((STRPTR)"RAM:pp/a//new", (STRPTR)"RAM:pp/b//a/new2") != 0);
    probe_ch('\n');
    look("RAM:pp/a/new2");
    probe_s("CreateDir at the root's parent ");
    drawer("RAM:/zz");
    look("RAM:zz");
    probe_s("DeleteFile ");
    probe_dec(DeleteFile((STRPTR)"RAM:pp/b//a/new2") != 0);
    probe_ch('\n');
    AssignLock((STRPTR)"PPA", 0);

    ram = 0;
    tree("PROGDIR:pp");
    all("PROGDIR:pp");
    all("PROGDIR:pp/a");
    return 0;
}
