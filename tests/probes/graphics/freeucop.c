/*
 * Probe: what FreeVPortCopLists() does with a user copper list: UCopIns
 * afterwards, and how much of its memory is free again (the UCopList itself,
 * its CopLists and their instructions, one list grown by CBump()).
 */
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/view.h>
#include <graphics/copper.h>
#include <graphics/gfxmacros.h>
#include <hardware/custom.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <inline/exec.h>
#include <inline/graphics.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct GfxBase *GfxBase = NULL;
#define CC ((struct Custom *)0xdff000)

int main(void)
{
    static const WORD room[] = { 20, 4 };
    static struct ViewPort vp;
    WORD i, k;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    if (!GfxBase)
        return 20;
    InitVPort(&vp);
    FreeVPortCopLists(&vp);
    for (i = 0; i < 2; i++) {
        struct UCopList *u;
        ULONG before, with, after;

        Forbid();
        before = AvailMem(0);
        u = AllocMem(sizeof(struct UCopList), MEMF_PUBLIC | MEMF_CLEAR);
        if (!u)
            return 20;
        CINIT(u, room[i]);
        for (k = 0; k < 10; k++)
            CMOVE(u, CC->color[k], k);
        CEND(u);
        vp.UCopIns = u;
        with = AvailMem(0);
        FreeVPortCopLists(&vp);
        after = AvailMem(0);
        Permit();
        probe_s("CINIT "); probe_dec(room[i]);
        probe_s(": UCopIns "); probe_s(vp.UCopIns ? "kept" : "NULL");
        probe_s(before > with ? ", allocated" : ", nothing allocated");
        probe_s(", still allocated "); probe_dec(before - after); probe_ch('\n');
    }
    probe_flush();
    return 0;
}
