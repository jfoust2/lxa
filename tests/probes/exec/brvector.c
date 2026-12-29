/*
 * Probe: a library whose vectors are short branches instead of JMPs, added
 * with AddLibrary() - the "environment" library that Aztec C's set
 * command copies into memory.  OpenLibrary(), CloseLibrary() and
 * RemLibrary() must call the vectors, not read an address out of them.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/libraries.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static LONG count[3];

int main(void)
{
    UWORD *m = AllocMem(24 + sizeof(struct Library) + 3 * 10, MEMF_PUBLIC | MEMF_CLEAR);
    struct Library *lib = (struct Library *)(m + 12), *l;
    UWORD *code = (UWORD *)(lib + 1);
    LONG i;

    /* vectors -6, -12, -18: bra.s to addq.l #1,count[i]; move.l a6,d0 or
     * moveq #0,d0; rts */
    for (i = 0; i < 3; i++) {
        UWORD *v = m + 12 - 3 * (i + 1), *c = code + 5 * i;
        v[0] = 0x6000 | ((UBYTE *)c - (UBYTE *)(v + 1));
        c[0] = 0x52b9;
        *(ULONG *)(c + 1) = (ULONG)&count[i];
        c[3] = i ? 0x7000 : 0x200e;
        c[4] = 0x4e75;
    }
    CacheClearU();
    lib->lib_Node.ln_Type = NT_LIBRARY;
    lib->lib_Node.ln_Name = "lxaprobe.brvector";
    lib->lib_NegSize = 24;
    lib->lib_PosSize = sizeof(struct Library);
    lib->lib_Version = 1;
    AddLibrary(lib);
    l = OpenLibrary((STRPTR)"lxaprobe.brvector", 0);
    P_BOOL("OpenLibrary returns it", l == lib);
    P_LONG("open calls", count[0]);
    if (l)
        CloseLibrary(l);
    P_LONG("close calls", count[1]);
    RemLibrary(lib);
    P_LONG("expunge calls", count[2]);
    Forbid();
    if (FindName(&SysBase->LibList, (STRPTR)"lxaprobe.brvector"))
        Remove(&lib->lib_Node);
    Permit();
    FreeMem(m, 24 + sizeof(struct Library) + 3 * 10);
    return 0;
}
