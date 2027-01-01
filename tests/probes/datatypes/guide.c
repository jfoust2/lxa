/*
 * Probe (Phase 254): an AmigaGuide file as a datatypes object in a
 * window - what the object tells, which gadgets it has, how it is drawn.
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

    P_SECTION("object");
    P_NULL("object", o); if (!o) return 0;
    about(o); state(o); methods(o); attrs(o); lines(o, 20);
    P_LONG("AddDTObject", AddDTObject(w, NULL, o, -1));
    look(o, "added"); gadgets(); methods(o); attrs(o); lines(o, 30);
    RefreshDTObjectA(o, w, NULL, NULL);
    messages("refreshed", 50); picture("drawn", 12, 16, 560, 90);
    return guide_close(o);
}
