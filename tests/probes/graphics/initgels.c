/*
 * Probe: which fields InitGels() sets.  Programs built on the RKM's
 * geltools fill in the GelsInfo (sprRsrvd, nextLine, collHandler, the
 * borders) first and call InitGels() last (Fish 33 dbuf.gels).
 */
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/gels.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *GfxBase;
static struct GelsInfo gi;
static struct VSprite head, tail;

static void dump(const char *name, APTR p, LONG n)
{
    UWORD *w = p;
    LONG i;
    probe_s(name);
    for (i = 0; i < n / 2; i++) {
        if (i + 1 < n / 2 && ((ULONG)w[i] << 16 | w[i + 1]) == (ULONG)&head) { probe_s(" head"); i++; }
        else if (i + 1 < n / 2 && ((ULONG)w[i] << 16 | w[i + 1]) == (ULONG)&tail) { probe_s(" tail"); i++; }
        else { probe_ch(' '); probe_hex(w[i], 4); }
    }
    probe_ch('\n');
}

int main(void)
{
    WORD i;

    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    for (i = 0; i < (WORD)sizeof(gi); i++) ((UBYTE *)&gi)[i] = 0x55;
    for (i = 0; i < (WORD)sizeof(head); i++) ((UBYTE *)&head)[i] = ((UBYTE *)&tail)[i] = 0x55;
    InitGels(&head, &tail, &gi);
    P_SECTION("after InitGels");
    dump("gelsinfo", &gi, sizeof(gi));
    dump("head", &head, sizeof(head));
    dump("tail", &tail, sizeof(tail));
    CloseLibrary(GfxBase);
    return 0;
}
