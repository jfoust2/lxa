/*
 * Probe: the copinit scan of programs written for the pre-V39 layout.
 * Fred Fish 646 KCommodity starts at GfxBase->copinit + 20 (sprstrtup in
 * the 1.x structure) and steps 8 bytes at a time, inside Forbid(), until
 * it finds a SPR0PTH move followed by a SPR0PTL move (0x0120 ... 0x0122).
 * 3.1's copinit has no such pair on that grid: the scan runs on through
 * memory and stops in Kickstart ROM.  lxa keeps a copy of the table with
 * such pairs in ROM; when it was lost the scan never ended and
 * KCommodity hung.  The probe bounds the scan at the end of the 24-bit
 * address space.
 */
#include <exec/types.h>
#include <exec/execbase.h>
#include <graphics/gfxbase.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct GfxBase *GfxBase = NULL;

int main(void)
{
    UWORD *p;
    ULONG steps = 0;
    BOOL found = FALSE;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 0);
    if (!GfxBase) {
        probe_s("no graphics.library\n");
        probe_flush();
        return 0;
    }
    P_SECTION("copinit scan from byte 20 in steps of 8");
    P_NULL("GfxBase->copinit", GfxBase->copinit);
    if (GfxBase->copinit) {
        Forbid();
        p = (UWORD *)((UBYTE *)GfxBase->copinit + 20);
        while ((ULONG)p < 0x01000000) {
            if (p[0] == 0x0120 && p[2] == 0x0122) {
                found = TRUE;
                break;
            }
            p += 4;
            steps++;
        }
        Permit();
        P_BOOL("pair found", found);
        P_BOOL("pair inside copinit", found && (ULONG)p < (ULONG)GfxBase->copinit + 192);
        P_BOOL("pair at or above 0xf80000 (Kickstart ROM)", found && (ULONG)p >= 0x00f80000);
    }
    CloseLibrary((struct Library *)GfxBase);
    probe_flush();
    return 0;
}
