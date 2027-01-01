/*
 * Probe: the supervisor stack (ExecBase SysStkLower..SysStkUpper) is not
 * free memory.  lxa left it on the free list: when ADPro had filled fast
 * RAM, the next process got it and an interrupt overwrote it.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;

int main(void)
{
    ULONG lo = (ULONG)SysBase->SysStkLower, hi = (ULONG)SysBase->SysStkUpper, sp, a;
    struct MemHeader *mh;
    struct MemChunk *mc;
    LONG overlap = 0;
    APTR old;

    Disable();
    old = SuperState();
    __asm volatile("move.l %%sp,%0" : "=r"(sp));
    UserState(old);
    Enable();
    (void)sp;
    P_BOOL("bounds set", lo && hi > lo);
    P_BOOL("at least 4 KB", hi - lo >= 4096);
    P_BOOL("in memory", TypeOfMem((APTR)lo) != 0);
    Forbid();
    for (mh = (struct MemHeader *)SysBase->MemList.lh_Head; mh->mh_Node.ln_Succ; mh = (struct MemHeader *)mh->mh_Node.ln_Succ)
        for (mc = mh->mh_First; mc; mc = mc->mc_Next) {
            a = (ULONG)mc;
            if (a < hi && a + mc->mc_Bytes > lo)
                overlap++;
        }
    Permit();
    P_LONG("free chunks inside", overlap);
    return 0;
}
