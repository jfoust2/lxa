/*
 * Probe: CWait(), CMove() and CBump() on a cleared UCopList that never saw
 * UCopperListInit() (Photon Paint does this): graphics allocates the first
 * block itself.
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

static void show(const char *what, struct UCopList *u)
{
    struct CopList *c;
    WORD i;

    probe_s(what);
    probe_s(": first "); probe_s(u->FirstCopList ? "set" : "NULL");
    probe_s(", current "); probe_s(!u->CopList ? "NULL" : u->CopList == u->FirstCopList ? "first" : "another"); probe_ch('\n');
    for (c = u->FirstCopList; c; c = c->Next) {
        probe_s("  block MaxCount "); probe_dec(c->MaxCount); probe_s(" Count "); probe_dec(c->Count);
        probe_s(" CopPtr at "); probe_dec(c->CopIns ? c->CopPtr - c->CopIns : -1); probe_s(" :");
        for (i = 0; c->CopIns && i < c->Count && i < 8; i++) {
            probe_ch(' '); probe_dec(c->CopIns[i].OpCode);
            if (c->CopIns[i].OpCode != CPRNXTBUF) {
                probe_ch('/'); probe_hex((UWORD)c->CopIns[i].u3.u4.u1.VWaitPos, 4);
                probe_ch('/'); probe_hex((UWORD)c->CopIns[i].u3.u4.u2.HWaitPos, 4);
            }
        }
        probe_ch('\n');
    }
}

int main(void)
{
    static struct ViewPort vp;
    struct UCopList *u;
    WORD i;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 39);
    if (!GfxBase)
        return 20;
    InitVPort(&vp);

    P_SECTION("CWait first");
    u = AllocMem(sizeof(struct UCopList), MEMF_PUBLIC | MEMF_CLEAR);
    CWait(u, 45, 0);
    show("CWait", u);
    CBump(u);
    show("CBump", u);
    probe_s("CMove result "); probe_dec(CMove(u, &CC->color[1], 0x123) != 0); probe_ch('\n');
    CBump(u);
    show("CMove, CBump", u);
    for (i = 0; i < 20; i++)
        CMOVE(u, CC->color[2], i);
    CEND(u);
    show("20 moves and CEND", u);
    vp.UCopIns = u;
    FreeVPortCopLists(&vp);

    P_SECTION("CMove first");
    u = AllocMem(sizeof(struct UCopList), MEMF_PUBLIC | MEMF_CLEAR);
    probe_s("CMove result "); probe_dec(CMove(u, &CC->color[1], 0x123) != 0); probe_ch('\n');
    show("CMove", u);
    CBump(u);
    show("CBump", u);
    vp.UCopIns = u;
    FreeVPortCopLists(&vp);

    P_SECTION("after UCopperListInit(8)");
    u = AllocMem(sizeof(struct UCopList), MEMF_PUBLIC | MEMF_CLEAR);
    UCopperListInit(u, 8);
    show("UCopperListInit(8)", u);
    CWAIT(u, 1, 0);
    show("CWAIT", u);
    vp.UCopIns = u;
    FreeVPortCopLists(&vp);
    probe_flush();
    return 0;
}
