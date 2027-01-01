/*
 * Probe (Phase 254): moving through a guide - links, the button row,
 * DTM_TRIGGER and DTM_GOTO.
 * rdd: time 60
 */
#include <devices/input.h>
#include <devices/inputevent.h>
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"
#include "guide.h"

static const char file[] =
"@database Test.guide\n@master Test.src\n@author Somebody\n@$VER: Test.guide 1.0 (1.1.95)\n@(c) Nobody\n@index Idx\n@help Hlp\n"
"@node Main \"The main page\"\nFirst @{\"link\" link second} here\n@{b}bold@{ub} @{i}ital@{ui} @{u}under@{uu}\n"
"@{fg shine}Sh@{fg text} @{bg fill}fi@{bg back}\n@{\" T \" link third 5}\n@{\"no\" link nowhere}\n\\@ \\\\ end\n@endnode\n"
"@node second \"The second page\"\n@next third\n@prev Main\n@toc third\nSecond @{\"Main\" link Main}\n\ttab\n@endnode\n"
"@node third \"The third page\"\nL0\nL1\nL2\nL3\nL4\nL5\nL6\nL7\nL8\nL9\nL10\nL11\nL12\nL13\nL14\nL15\n@endnode\n"
"@node Idx \"Index\"\nindex\n@endnode\n@node Hlp \"Help\"\nhelp\n@endnode\n";

int main(void)
{
    static struct TagItem t[] = { { GA_Left, 16 }, { GA_Top, 20 }, { GA_Width, 530 }, { GA_Height, 90 }, { GA_ID, 5 }, { GA_RelVerify, TRUE }, { GA_Immediate, TRUE }, { ICA_TARGET, ICTARGET_IDCMP }, { TAG_DONE } };
    Object *o = guide_open(t, file, 560, 130);
    int i;

    if (!o) return 0;
    AddDTObject(w, NULL, o, -1); look(o, "added");
    P_SECTION("links");
    click(o, 72, 39, "second");
    click(o, 84, 39, "main");
    click(o, 24, 69, "third, line 5");
    P_SECTION("triggers");
    {
        static const struct { ULONG fn; const char *name; } f[] = { { STM_RETRACE, "retrace" }, { STM_BROWSE_NEXT, "next" }, { STM_BROWSE_NEXT, "next" }, { STM_BROWSE_PREV, "prev" }, { STM_CONTENTS, "contents" }, { STM_INDEX, "index" }, { 17, "help" }, { STM_RETRACE, "retrace" }, { STM_RETRACE, "retrace" }, { STM_NEXT_FIELD, "next field" }, { STM_ACTIVATE_FIELD, "activate field" } };
        for (i = 0; i < 11; i++) { probe_s(f[i].name); P_LONG(" returns", trigger(o, f[i].fn, NULL)); look(o, " then"); }
    }
    P_SECTION("goto");
    P_LONG("goto second", goto_(o, "second")); look(o, " then");
    P_LONG("goto nowhere", goto_(o, "nowhere")); look(o, " then");
    P_SECTION("the button row");
    goto_(o, "second"); look(o, "second");
    { static const WORD bx[] = { 50, 138, 220, 302, 384, 466 }; static const char *bn[] = { "Contents", "Index", "Help", "Retrace", "Browse <", "Browse >" };
      for (i = 0; i < 6; i++) { goto_(o, "second"); look(o, "-"); click(o, bx[i], 26, bn[i]); } }
    return guide_close(o);
}
