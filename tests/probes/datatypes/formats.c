/*
 * Probe (Phase 253): ILBM variants through ilbm.datatype/picture.datatype -
 * depths, ByteRun1, colour maps that do not fit the depth,
 * half a body, all remapped to a 32 colour screen.  (Files with a mask
 * plane, BMHD masking 1, crash 3.1's ilbm.datatype: not probed.)
 */
#include "dtprobe.h"

static struct Screen *s;

static void one(const char *what, int w, int h, int d, int comp, int mask, ULONG camg, int flags, int remap)
{
    Object *o;
    ULONG m = 1, n = 0;

    P_SECTION(what);
    ilbm("RAM:b.iff", w, h, d, comp, mask, camg, flags);
    o = mk("RAM:b.iff", PDTA_Remap, remap, PDTA_Screen, (ULONG)s, TAG_DONE, 0);
    if (!o) return;
    get1(o, PDTA_ModeID, &m); get1(o, PDTA_NumColors, &n);
    P_HEX("  mode", m); P_LONG("  colours", n);
    show_bmhd(o); P_HEX("  proclayout", proclayout(o)); show_colors(o);
    get1(o, PDTA_NumAlloc, &n); P_LONG("  allocated", n);
    show_maps(o, w, flags & F_TRUNC ? h / 2 : h);      /* 3.1 decodes old bytes of its buffer for the rest */
    DisposeDTObject(o);
}

int main(void)
{
    static UWORD pens[] = { ~0 };
    static struct ColorSpec cols[] = { {0,10,10,10},{1,0,0,0},{2,15,15,15},{3,6,8,11},{-1,0,0,0} };
    static struct TagItem st[] = { { SA_Width, 320 }, { SA_Height, 200 }, { SA_Depth, 5 }, { SA_SharePens, 1 }, { SA_Pens, (ULONG)pens }, { SA_Colors, (ULONG)cols }, { SA_Quiet, 1 }, { TAG_DONE } };

    if (!dt_open()) return 0;
    s = OpenScreenTagList(NULL, st);
    if (!s) return 0;
    show_rows = 3;
    one("1 plane", 33, 5, 1, 0, 0, ~0UL, 0, 1);
    one("1 plane packed", 33, 5, 1, 1, 0, ~0UL, 0, 1);
    one("2 planes, transparent colour", 33, 5, 2, 1, 2, ~0UL, 0, 1);
    one("2 planes, long colour map", 33, 5, 2, 1, 0, ~0UL, F_MORECMAP, 1);
    one("3 planes, no colour map", 33, 5, 3, 1, 0, ~0UL, F_NOCMAP, 1);
    one("4 planes hires lace", 33, 5, 4, 1, 0, 0x8004, 0, 1);
    one("3 planes, half a body", 33, 6, 3, 1, 0, 0, F_TRUNC, 1);
    CloseScreen(s);
    dt_close();
    return 0;
}
