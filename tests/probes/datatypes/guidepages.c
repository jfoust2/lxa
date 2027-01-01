/*
 * Probe (Phase 254): which pages a guide's buttons lead to when it does
 * not say, titles, links to other files and lines, errors.
 * rdd: time 120
 */
#include <devices/input.h>
#include <devices/inputevent.h>
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"
#include "guide.h"

static struct TagItem t[] = { { GA_Left, 8 }, { GA_Top, 14 }, { GA_Width, 500 }, { GA_Height, 96 }, { GA_ID, 5 }, { GA_RelVerify, TRUE }, { GA_Immediate, TRUE }, { ICA_TARGET, ICTARGET_IDCMP }, { TAG_DONE } };

static const char file[] =
"@database t\n@help h\n@node Main\nmain @{\"l\" link a/main}\n@endnode\n@node two \"Two\"\n@title \"Other\"\ntwo\n@endnode\n@node THREE \"\"\nthree\n@endnode\n@node h \"Help\"\n@help two\n@index two\nhelp\n@endnode\n";
static const char file2[] =
"@database u\n@help x\n@toc x\n@node Main \"U main\"\numain\n@endnode\n@node x \"U x\"\nux\n@endnode\n";

static void go(Object *o, const char *n) { probe_s("goto "); probe_s(n); probe_ch(' '); probe_dec(goto_(o, n)); messages("", 40); RefreshDTObjectA(o, w, NULL, NULL); Delay(5); hash("  window"); }
static void tr(Object *o, ULONG f, const char *n) { probe_s(n); probe_ch(' '); probe_dec(trigger(o, f, NULL)); messages("", 40); RefreshDTObjectA(o, w, NULL, NULL); Delay(5); hash("  window"); }

int main(void)
{
    Object *o = guide_open(t, NULL, 520, 116);

    wr("RAM:t.guide", file, -1); wr("RAM:u.guide", file2, -1); wr("RAM:plain.txt", "plain text\nline two\n", -1);
    if (!(o = NewDTObjectA((APTR)"RAM:t.guide", t))) return 0;
    AddDTObject(w, NULL, o, -1); messages("added", 40); RefreshDTObjectA(o, w, NULL, NULL); Delay(5);
    P_SECTION("defaults");
    tr(o, STM_BROWSE_PREV, "prev of the first"); tr(o, STM_BROWSE_NEXT, "next"); tr(o, STM_CONTENTS, "contents"); tr(o, STM_INDEX, "index");
    go(o, "TWO"); go(o, "three"); tr(o, STM_BROWSE_NEXT, "next"); tr(o, STM_BROWSE_NEXT, "next of the last"); tr(o, STM_INDEX, "index of the node"); to(220, 20); button(1); button(0); messages("help", 40); RefreshDTObjectA(o, w, NULL, NULL); Delay(5); hash("  window");
    go(o, "Main"); tr(o, STM_CONTENTS, "contents of Main");
    P_SECTION("other files");
    go(o, "RAM:u.guide/Main"); go(o, "x"); tr(o, STM_CONTENTS, "contents"); tr(o, STM_RETRACE, "retrace"); tr(o, STM_RETRACE, "retrace"); tr(o, STM_RETRACE, "retrace");
    go(o, "u.guide/x"); go(o, "RAM:u.guide"); go(o, "RAM:none.guide/Main"); go(o, "RAM:u.guide/none"); go(o, "RAM:plain.txt/Main"); tr(o, STM_RETRACE, "retrace"); go(o, "RAM:plain.txt"); go(o, "");
    ilbm("RAM:p.iff", 40, 20, 2, 0, 0, 0x8000, 0); go(o, "RAM:p.iff/Main"); tr(o, STM_BROWSE_NEXT, "next"); tr(o, STM_CONTENTS, "contents"); tr(o, STM_RETRACE, "retrace");
    P_SECTION("commands");
    probe_s("command "); probe_dec(trigger(o, STM_COMMAND, "link two")); messages("", 40); RefreshDTObjectA(o, w, NULL, NULL); Delay(5); hash("  window");
    probe_s("command "); probe_dec(trigger(o, STM_COMMAND, "alink Main 0")); messages("", 40); RefreshDTObjectA(o, w, NULL, NULL); Delay(5); hash("  window");
    RemoveDTObject(w, o); DisposeDTObject(o);
    P_SECTION("no @help, no @index");
    wr("RAM:v.guide", "@database v\n@node Main\nx\n@{b}\n@endnode\n", -1);
    if ((o = NewDTObjectA((APTR)"RAM:v.guide", t)))
    {
        AddDTObject(w, NULL, o, -1); messages("added", 40); RefreshDTObjectA(o, w, NULL, NULL); Delay(5); hash("  window");
        tr(o, STM_INDEX, "index"); to(220, 20); button(1); button(0); messages("help", 40); RefreshDTObjectA(o, w, NULL, NULL); Delay(5); picture("page", 8, 14, 508, 60);
    }
    return guide_close(o);
}
