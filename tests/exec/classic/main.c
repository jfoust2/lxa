/*
 * classic - the machine of `lxa --classic`: what 68000 programs rely on
 *
 * All RAM lies below 16 MB (programs keep flags in, or clear, the top byte
 * of an address: "more" on AMICUS disks overruns a buffer by the NUL that
 * hits the top byte of the saved A5) and MOVE from SR works in user mode
 * ("Fractals" on AMICUS 15).
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include <stdio.h>

extern struct ExecBase *SysBase;

static int errors;

static void check(const char *what, int ok)
{
    printf("%s: %s\n", ok ? "OK" : "FAIL", what);
    if (!ok)
        errors++;
}

int main(void)
{
    struct MemHeader *mh;
    ULONG local, sr = 0xffffffff;
    int low = 1;
    APTR p;

    check("stack below 16 MB", (ULONG)&local < 0x01000000);

    Forbid();
    for (mh = (struct MemHeader *)SysBase->MemList.lh_Head; mh->mh_Node.ln_Succ;
         mh = (struct MemHeader *)mh->mh_Node.ln_Succ)
        if ((ULONG)mh->mh_Upper > 0x01000000)
            low = 0;
    Permit();
    check("all memory below 16 MB", low);

    p = AllocMem(1024 * 1024, MEMF_FAST | MEMF_CLEAR);
    check("1 MB of fast RAM", p != NULL && (ULONG)p >= 0x00200000);
    if (p)
    {
        ((ULONG *)p)[1000] = 0x12345678;
        check("fast RAM holds data", ((ULONG *)p)[1000] == 0x12345678);
        FreeMem(p, 1024 * 1024);
    }

    __asm volatile ("move.w sr,%0" : "+d" (sr));
    check("MOVE from SR in user mode", (sr & 0x2000) == 0 && (sr >> 16) == 0xffff);

    printf(errors ? "FAIL: classic\n" : "PASS: classic\n");
    return errors ? 20 : 0;
}
