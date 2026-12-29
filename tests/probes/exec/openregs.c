/*
 * Probe: what OpenLibrary() and OldOpenLibrary() leave in A0 and A1.
 * Fish 590 EquiLog reads GfxBase->DisplayFlags through A0.
 */
#include <exec/types.h>
#include <exec/execbase.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static ULONG r[4];

static void call(const char *name, LONG old, ULONG version)
{
    register ULONG *res __asm("a3") = r;
    register const char *n __asm("a1") = name;
    register ULONG v __asm("d0") = version;
    register LONG o __asm("d2") = old;
    register ULONG base __asm("a2") = (ULONG)SysBase;

    __asm volatile ("move.l a6,-(sp)\n\tmove.l a2,a6\n\tmove.l #0x11111111,a0\n\ttst.l d2\n\tbeq 1f\n\tjsr -408(a6)\n\tbra 2f\n"
                    "1:\tjsr -552(a6)\n2:\tmovem.l d0/d1/a0/a1,(a3)\n\tmove.l (sp)+,a6"
                    : "+r" (n), "+r" (v) : "r" (res), "r" (o), "r" (base) : "d1", "a0", "cc", "memory");
}

int main(void)
{
    static const char *const n[] = { "graphics.library", "intuition.library", "dos.library", "exec.library", "utility.library",
        "layers.library", "gadtools.library", "expansion.library", "icon.library", "diskfont.library", "nosuch.library" };
    int i, k;

    for (i = 0; i < 11; i++)
        for (k = 0; k < 3; k++) {
            call(n[i], k == 1, k == 2 ? 99 : 0);
            probe_s(k == 1 ? "OldOpenLibrary " : k ? "OpenLibrary 99 " : "OpenLibrary ");
            probe_s(n[i]);
            probe_s(r[0] ? " opened" : " NULL");
            if (r[0])
                probe_s(", A0 ");
            probe_s(!r[0] ? "" : !r[2] ? "0" : r[2] == r[0] ? "base" : r[2] == 0x11111111 ? "kept" : r[2] == (ULONG)SysBase ? "SysBase" : "other");
            probe_s(", A1 ");
            probe_s(!r[3] ? "0" : r[3] == r[0] ? "base" : r[3] == (ULONG)n[i] ? "name" : r[3] == (ULONG)SysBase ? "SysBase" : "other");
            probe_ch('\n');
            if (r[0])
                CloseLibrary((struct Library *)r[0]);
        }
    return 0;
}
