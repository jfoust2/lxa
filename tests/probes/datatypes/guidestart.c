/*
 * Probe (Phase 254): the page a guide's object starts with, and guides
 * without the usual one.
 */
#include <devices/input.h>
#include <devices/inputevent.h>
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"
#include "guide.h"

static struct TagItem t[] = { { GA_Left, 8 }, { GA_Top, 14 }, { GA_Width, 500 }, { GA_Height, 96 }, { GA_ID, 5 }, { ICA_TARGET, ICTARGET_IDCMP }, { DTA_NodeName, 0 }, { TAG_DONE } };

static void one(const char *file, const char *node)
{
    Object *o;
    t[6].ti_Tag = node ? DTA_NodeName : TAG_IGNORE; t[6].ti_Data = (ULONG)node;
    probe_s(file); probe_ch(' '); probe_s(node ? node : "-"); probe_ch('\n'); SetIoErr(0);
    if (!(o = NewDTObjectA((APTR)file, t))) { probe_s("  no object "); probe_dec(IoErr()); probe_ch('\n'); return; }
    AddDTObject(w, NULL, o, -1); messages("added", 30); RefreshDTObjectA(o, w, NULL, NULL); Delay(5);
    RemoveDTObject(w, o); DisposeDTObject(o);
}

int main(void)
{
    Object *o = guide_open(t, NULL, 520, 116);

    wr("RAM:a.guide", "@database a\n@help h\n@node Main \"M\"\nmain\n@endnode\n@node h \"H\"\nhelp\n@endnode\n", -1);
    wr("RAM:b.guide", "@database b\n@help h\n@node first \"F\"\nfirst\n@endnode\n@node h \"H\"\nhelp\n@endnode\n", -1);
    wr("RAM:c.guide", "@database c\nno nodes here\n", -1);
    one("RAM:a.guide", NULL); one("RAM:a.guide", "H"); one("RAM:a.guide", "nowhere"); one("RAM:b.guide", NULL); one("RAM:b.guide", "first"); one("RAM:c.guide", NULL);
    return guide_close(o);
}
