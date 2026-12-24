/*
 * Probe: CloneTagItems() of tag lists without a user tag.  The gadget loop
 * GadToolsBox generates (Fish 731, Oberon AllInOneTest) clones each
 * gadget's tag list - just TAG_DONE for its GENERIC_KIND gadgets - and
 * gives up when the clone is NULL.
 */
#include <exec/types.h>
#include <exec/libraries.h>
#include <utility/tagitem.h>
#include <clib/exec_protos.h>
#include <clib/utility_protos.h>
#include <inline/exec.h>
#include <inline/utility.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct Library *UtilityBase;

static void one(const char *label, struct TagItem *src)
{
    struct TagItem *c = CloneTagItems(src);

    probe_s(label);
    probe_s(": ");
    if (!c) {
        probe_s("NULL\n");
        return;
    }
    probe_s("a list, first tag ");
    probe_dec((LONG)c->ti_Tag);
    probe_s(", NextTagItem ");
    {
        struct TagItem *state = c;
        probe_s(NextTagItem(&state) ? "an item" : "none");
    }
    probe_ch('\n');
    FreeTagItems(c);
}

int main(void)
{
    static struct TagItem done[] = { { TAG_DONE, 0 } };
    static struct TagItem ignore[] = { { TAG_IGNORE, 5 }, { TAG_DONE, 0 } };
    static struct TagItem skip[] = { { TAG_SKIP, 1 }, { TAG_USER + 1, 7 }, { TAG_DONE, 0 } };
    static struct TagItem more[] = { { TAG_MORE, 0 } };
    static struct TagItem user[] = { { TAG_USER + 1, 7 }, { TAG_DONE, 0 } };

    UtilityBase = OpenLibrary((STRPTR)"utility.library", 37);
    if (!UtilityBase)
        return 20;
    more[0].ti_Data = (ULONG)done;
    one("NULL", NULL);
    one("TAG_DONE", done);
    one("TAG_IGNORE TAG_DONE", ignore);
    one("TAG_SKIP over the only tag", skip);
    one("TAG_MORE to TAG_DONE", more);
    one("one user tag", user);
    CloseLibrary(UtilityBase);
    probe_flush();
    return 0;
}
