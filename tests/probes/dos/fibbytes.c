/*
 * Probe: which bytes of a FileInfoBlock do Examine(), ExNext() and
 * ExamineFH() write?  The 1.x C: commands (Protect, Dir, Search, Assign)
 * keep a block of 57 longs (228 bytes) on their BCPL stack, so nothing
 * may be written behind fib_OwnerGID.
 * rdd: volume FFS
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <string.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;

static ULONG mem[80];           /* 260 bytes and a guard */
#define FIB ((struct FileInfoBlock *)mem)

static void fill(void) { memset(mem, 0xa5, sizeof(mem)); }

static void show(const char *what, LONG ok)
{
    const UBYTE *b = (const UBYTE *)mem;
    LONG i, last = -1, tail = 0, name = 0;

    for (i = 0; i < (LONG)sizeof(mem); i++)
        if (b[i] != 0xa5)
            last = i;
    for (i = 228; i < (LONG)sizeof(mem); i++)
        if (b[i] != 0xa5)
            tail++;
    for (i = 8 + strlen((const char *)b + 8) + 1; i < 116; i++)
        if (b[i] != 0xa5)
            name++;
    P_SECTION(what);
    P_LONG("ok", ok);
    P_LONG("last byte written", last);
    P_LONG("bytes written from 228 on", tail);
    P_LONG("name area behind the name touched", name != 0);
    P_HEX("owner", *(ULONG *)(b + 224));
}

static void volume(const char *dir, const char *file)
{
    BPTR l, fh;

    if ((l = CreateDir((STRPTR)dir)))
        UnLock(l);
    if ((fh = Open((STRPTR)file, MODE_NEWFILE)))
    {
        Write(fh, (APTR)"abc", 3);
        Close(fh);
    }
    SetComment((STRPTR)file, (STRPTR)"note");
    P_SECTION(dir);
    if ((l = Lock((STRPTR)file, SHARED_LOCK)))
    {
        fill();
        show("Examine file", Examine(l, FIB));
        UnLock(l);
    }
    if ((l = Lock((STRPTR)dir, SHARED_LOCK)))
    {
        fill();
        show("Examine directory", Examine(l, FIB));
        memset((UBYTE *)mem + 116, 0xa5, sizeof(mem) - 116);    /* the key stays */
        show("ExNext", ExNext(l, FIB));
        memset((UBYTE *)mem + 116, 0xa5, sizeof(mem) - 116);
        P_LONG("ExNext at the end", ExNext(l, FIB));
        P_HEX("long at 228", mem[57]);
        UnLock(l);
    }
    if ((fh = Open((STRPTR)file, MODE_OLDFILE)))
    {
        fill();
        show("ExamineFH", ExamineFH(fh, FIB));
        Close(fh);
    }
}

int main(void)
{
    volume("RAM:fibdir", "RAM:fibdir/afile");
    volume("FFS:fibdir", "FFS:fibdir/afile");
    return 0;
}
