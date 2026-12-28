/*
 * Probe: the name a disk font has in memory when it was asked for in other
 * letters, and what AvailFonts() then lists.
 */
#include "dfprobe.h"

static void show(const char *what, const char *name, UWORD size)
{
    static UBYTE buf[6000];
    struct AvailFontsHeader *h = (struct AvailFontsHeader *)buf;
    struct AvailFonts *a = (struct AvailFonts *)(h + 1);
    struct TextAttr ta;
    struct TextFont *f, *g;
    int i;

    ta.ta_Name = (STRPTR)name;
    ta.ta_YSize = size;
    ta.ta_Style = 0;
    ta.ta_Flags = 0;
    f = OpenDiskFont(&ta);
    probe_s(what); probe_s(": "); probe_s(f ? f->tf_Message.mn_Node.ln_Name : "(none)");
    probe_ch(' '); probe_dec(f ? f->tf_YSize : 0);
    g = OpenFont(&ta);
    probe_s(" OpenFont "); probe_s(g ? g == f ? "same" : g->tf_Message.mn_Node.ln_Name : "(none)"); probe_ch('\n');
    if (AvailFonts((STRPTR)buf, sizeof(buf), AFF_MEMORY | AFF_SCALED) == 0)
        for (i = 0; i < h->afh_NumEntries; i++)
            if (a[i].af_Attr.ta_Name[0] == 'l' || a[i].af_Attr.ta_Name[0] == 'L') {
                probe_s("  "); probe_s((char *)a[i].af_Attr.ta_Name); probe_ch(' ');
                probe_dec(a[i].af_Attr.ta_YSize); probe_ch('\n');
            }
    if (g)
        CloseFont(g);
    if (f)
        CloseFont(f);
}

int main(void)
{
    if (df_open_libs())
        return 20;
    if (!df_setup())
        return 20;
    show("capitals", "LXPROP.FONT", 8);
    show("its own name", "lxprop.font", 8);
    show("capitals, scaled", "LXPROP.FONT", 16);
    show("mixed", "LxFixed.Font", 10);
    show("its own name, scaled", "lxfixed.font", 20);
    show("its own name", "lxfixed.font", 10);
    df_cleanup();
    df_close_libs();
    probe_flush();
    return 0;
}
