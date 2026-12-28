/*
 * Probe: the order of GfxBase->TextFonts after AddFont() and which of two
 * fonts of the same name and size OpenFont() finds.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <graphics/text.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct GfxBase *GfxBase;
static struct TextFont f[5];
static char id[5][2] = { "a", "b", "c", "d", "e" };

static int which(struct TextFont *t)
{
    int i;

    for (i = 0; i < 5; i++)
        if (t == &f[i])
            return i;
    return -1;
}

static void list(const char *what)
{
    struct Node *n;

    probe_s(what); probe_s(":");
    Forbid();
    for (n = GfxBase->TextFonts.lh_Head; n->ln_Succ; n = n->ln_Succ) {
        int i = which((struct TextFont *)n);

        if (i >= 0) {
            probe_ch(' '); probe_ch('a' + i);
        } else if (n->ln_Name && !strcmp(n->ln_Name, "topaz.font")) {
            probe_s(" topaz"); probe_dec(((struct TextFont *)n)->tf_YSize); probe_s(" pri "); probe_dec(n->ln_Pri);
        }
    }
    Permit();
    probe_ch('\n');
}

static void open(const char *what, UWORD size, UBYTE style)
{
    struct TextAttr ta;
    struct TextFont *t;

    ta.ta_Name = (STRPTR)"lxaddfont.font";
    ta.ta_YSize = size;
    ta.ta_Style = style;
    ta.ta_Flags = 0;
    t = OpenFont(&ta);
    probe_s(what); probe_s(" -> "); probe_dec(which(t)); probe_ch('\n');
    if (t)
        CloseFont(t);
}

int main(void)
{
    static const BYTE pri[5] = { 0, 0, 5, -5, 0 };
    static const UBYTE size[5] = { 8, 8, 8, 8, 10 };
    struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct TextFont *t;
    int i;

    GfxBase = (struct GfxBase *)OpenLibrary("graphics.library", 37);
    t = OpenFont(&ta);
    for (i = 0; i < 5; i++) {
        f[i] = *t;
        f[i].tf_Extension = NULL;
        f[i].tf_Message.mn_Node.ln_Name = "lxaddfont.font";
        f[i].tf_Message.mn_Node.ln_Pri = pri[i];
        f[i].tf_YSize = size[i];
        f[i].tf_Flags = FPF_DISKFONT | FPF_DESIGNED;
        AddFont(&f[i]);
        list(id[i]);
        open("open 8", 8, 0);
    }
    open("open 9", 9, 0);
    open("open 10", 10, 0);
    open("open 10 bold", 10, FSF_BOLD);
    for (i = 0; i < 5; i++)
        RemFont(&f[i]);
    CloseFont(t);
    list("removed");
    probe_flush();
    return 0;
}
