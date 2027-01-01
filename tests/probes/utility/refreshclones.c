/*
 * Probe (Phase 253): RefreshTagItemClones() puts a filtered or changed copy
 * of a tag list back to the original: tags and data, by position, whatever
 * the copy holds. MultiView filters one copy twice that way.
 */
#include <exec/types.h>
#include <utility/tagitem.h>
#include <proto/exec.h>
#include <proto/utility.h>
#include "probe.h"

struct Library *UtilityBase = NULL;

static void show(const char *what, struct TagItem *t, int n)
{
    int i;
    probe_s(what);
    for (i = 0; i < n; i++)
    {
        probe_s(" ");
        probe_hex(t[i].ti_Tag, 8);
        probe_s("=");
        probe_hex(t[i].ti_Data, 8);
    }
    probe_s("\n");
}

int main(void)
{
    static struct TagItem more[] = { { TAG_USER + 7, 7 }, { TAG_IGNORE, 77 }, { TAG_USER + 8, 8 }, { TAG_DONE, 9 } };
    static struct TagItem o[] = { { TAG_USER + 1, 1 }, { TAG_IGNORE, 11 }, { TAG_USER + 2, 2 }, { TAG_SKIP, 1 },
                                  { TAG_USER + 3, 3 }, { TAG_USER + 4, 4 }, { TAG_MORE, (ULONG)more } };
    static struct TagItem two[] = { { TAG_USER + 21, 21 }, { TAG_USER + 22, 22 }, { TAG_DONE, 23 } };
    static struct TagItem none[] = { { TAG_DONE, 24 } };
    static Tag f[] = { TAG_USER + 2, TAG_USER + 7, TAG_DONE };
    struct TagItem b[10], *c;
    int i, k;

    UtilityBase = OpenLibrary("utility.library", 36);
    c = CloneTagItems(o);
    show("clone", c, 6);
    FilterTagItems(c, f, TAGFILTER_AND);
    show("filtered", c, 6);
    RefreshTagItemClones(c, o);
    show("refreshed", c, 6);
    FilterTagItems(c, f, TAGFILTER_NOT);
    RefreshTagItemClones(c, o);
    show("again", c, 6);
    for (i = 0; i < 6; i++) { c[i].ti_Tag = TAG_USER + 50 + i; c[i].ti_Data = 50 + i; }
    RefreshTagItemClones(c, o);
    show("all changed", c, 6);

    for (k = 0; k < 4; k++)
    {
        struct TagItem *src = k == 0 ? two : k == 1 ? none : k == 2 ? NULL : o;
        for (i = 0; i < 10; i++) { b[i].ti_Tag = TAG_USER + 60 + i; b[i].ti_Data = 60 + i; }
        b[k == 3 ? 2 : 8].ti_Tag = TAG_DONE;    /* k = 3: the copy is shorter than the original */
        RefreshTagItemClones(b, src);
        show(k == 0 ? "shorter original" : k == 1 ? "empty original" : k == 2 ? "no original" : "shorter copy", b, 9);
    }
    show("original", o, 6);
    FreeTagItems(c);
    return 0;
}
