/*
 * Probe: LoadView(NULL), WaitTOF() and freeing rasters with the "other"
 * call.  Kingpin calls LoadView(NULL) to blank the display before it takes
 * over (AROS PR 1890); programs free planes from AllocRaster() with
 * FreeMem(p, RASSIZE(w, h)) and planes from AllocMem() with FreeRaster()
 * (AROS PR 1774), which only works if AllocRaster is a plain AllocMem of
 * RASSIZE in chip memory.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/gfxbase.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <inline/exec.h>
#include <inline/graphics.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct GfxBase *GfxBase = NULL;

static void restored(const char *label, ULONG before)
{
    P_BOOL(label, AvailMem(MEMF_CHIP) == before);
}

int main(void)
{
    struct View *old;
    PLANEPTR p;
    ULONG chip;

    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 37);
    if (!GfxBase)
        return 20;

    P_SECTION("LoadView(NULL)");
    old = GfxBase->ActiView;
    WaitTOF();
    LoadView(NULL);
    P_NULL("ActiView after LoadView(NULL)", GfxBase->ActiView);
    WaitTOF();
    WaitTOF();
    P_BOOL("WaitTOF returns with no view", TRUE);
    LoadView(old);
    WaitTOF();
    P_BOOL("ActiView restored", GfxBase->ActiView == old);

    P_SECTION("AllocRaster / FreeMem");
    Forbid();
    chip = AvailMem(MEMF_CHIP);
    p = AllocRaster(320, 200);
    P_NULL("AllocRaster(320,200)", p);
    P_BOOL("in chip memory", p && (TypeOfMem(p) & MEMF_CHIP) != 0);
    P_BOOL("word aligned", ((ULONG)p & 1) == 0);
    P_LONG("chip used", (LONG)(chip - AvailMem(MEMF_CHIP)));
    FreeMem(p, RASSIZE(320, 200));
    restored("FreeMem(RASSIZE) gives it all back", chip);

    chip = AvailMem(MEMF_CHIP);
    p = AllocMem(RASSIZE(320, 200), MEMF_CHIP);
    FreeRaster(p, 320, 200);
    restored("AllocMem(RASSIZE) + FreeRaster gives it all back", chip);

    chip = AvailMem(MEMF_CHIP);
    p = AllocRaster(17, 3);
    P_LONG("AllocRaster(17,3) chip used", (LONG)(chip - AvailMem(MEMF_CHIP)));
    FreeRaster(p, 17, 3);
    restored("FreeRaster(17,3) gives it all back", chip);
    Permit();

    CloseLibrary((struct Library *)GfxBase);
    return 0;
}
