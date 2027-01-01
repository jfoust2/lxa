/*
 * Probe (Phase 253): ILBM variants through ilbm.datatype/picture.datatype -
 * more colours than the screen has, HAM and extra halfbrite,
 * remapped to a 32 colour screen.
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
    show_maps(o, w, h);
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
    show_rows = 2;
    one("5 planes", 36, 8, 5, 1, 0, 0, 0, 1);
    one("6 planes", 36, 8, 6, 1, 0, 0, 0, 1);
    one("8 planes", 36, 8, 8, 1, 0, 0, 0, 1);
    one("extra halfbrite", 36, 8, 6, 1, 0, 0x80, 0, 1);
    one("HAM6", 36, 8, 6, 1, 0, 0x800, 0, 1);
    one("HAM8", 36, 8, 8, 1, 0, 0x800, 0, 1);
    one("HAM6, no remap", 36, 8, 6, 1, 0, 0x800, 0, 0);
    CloseScreen(s);
    dt_close();
    return 0;
}
