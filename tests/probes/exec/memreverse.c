/*
 * Probe: where MEMF_REVERSE allocations come from.  AmigaOS 3.1 takes them
 * from the top of the highest free chunk, so they stay away from normal
 * allocations; doing otherwise fragments memory (AROS PR 2075).  Prints
 * address relations only.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;

int main(void)
{
    UBYTE *n1, *n2, *r1, *r2, *c1, *cr;

    Forbid();
    n1 = AllocMem(64, MEMF_PUBLIC);
    r1 = AllocMem(64, MEMF_PUBLIC | MEMF_REVERSE);
    r2 = AllocMem(64, MEMF_PUBLIC | MEMF_REVERSE);
    n2 = AllocMem(64, MEMF_PUBLIC);
    c1 = AllocMem(64, MEMF_CHIP);
    cr = AllocMem(64, MEMF_CHIP | MEMF_REVERSE);
    Permit();

    P_BOOL("reverse above normal", r1 > n1 && r1 > n2);
    P_BOOL("second reverse below first", r2 < r1);
    P_BOOL("second reverse right below first", r2 + 64 == r1);
    P_BOOL("normal allocations stay low", n2 < r2);
    P_BOOL("chip reverse above chip normal", cr > c1);
    P_BOOL("chip reverse is chip memory", (TypeOfMem(cr) & MEMF_CHIP) != 0);

    FreeMem(cr, 64);
    FreeMem(c1, 64);
    FreeMem(n2, 64);
    FreeMem(r2, 64);
    FreeMem(r1, 64);
    FreeMem(n1, 64);
    return 0;
}
