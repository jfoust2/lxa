/*
 * Probe (Phase 254): how the links of a guide are drawn.
 * rdd: time 90
 */
#include <devices/input.h>
#include <devices/inputevent.h>
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"
#include "guide.h"

static struct TagItem t[] = { { GA_Left, 8 }, { GA_Top, 14 }, { GA_Width, 500 }, { GA_Height, 96 }, { GA_ID, 5 }, { GA_RelVerify, TRUE }, { GA_Immediate, TRUE }, { ICA_TARGET, ICTARGET_IDCMP }, { TAG_DONE } };

/* the page a small guide shows, from its first row on */
static void page(const char *what, const char *file, int rows, int cols)
{
    ULONG v, h;
    Object *o;
    probe_s(what); probe_ch(':');
    wr("RAM:t.guide", file, -1);
    if (!(o = NewDTObjectA((APTR)"RAM:t.guide", t))) { probe_s(" no object "); probe_dec(IoErr()); probe_ch('\n'); return; }
    AddDTObject(w, NULL, o, -1);
    if ((h = ready()) != 1) { probe_s(h ? " error" : " not ready"); probe_ch('\n'); RemoveDTObject(w, o); DisposeDTObject(o); return; }
    v = h = 0; get1(o, DTA_TotalVert, &v); get1(o, DTA_TotalHoriz, &h);
    probe_s(" total "); probe_dec(v); probe_ch('x'); probe_dec(h);
    v = h = 0; get1(o, DTA_VertUnit, &v); get1(o, DTA_HorizUnit, &h);
    probe_s(" units "); probe_dec(v); probe_ch(','); probe_dec(h); probe_ch('\n');
    RefreshDTObjectA(o, w, NULL, NULL);
    Delay(5);
    picture(" page", 8, 29, 8 + cols, 29 + rows * 10);
    RemoveDTObject(w, o); DisposeDTObject(o);
    SetAPen(w->RPort, 0); RectFill(w->RPort, 4, 12, 512, 112);
}
#define G(body) "@database t\n@help Main\n@node Main\n" body "\n@endnode\n"
#define N(head, body) "@database t\n@help Main\n" head "\n@node Main\n" body "\n@endnode\n"

int main(void)
{
    guide_open(t, NULL, 520, 116);
    page("first", G("a @{\"xy\" link Main} b"), 3, 180);
    page("two", G("@{\"xy\" link Main} @{\"z\" link Main}"), 3, 180);
    page("blank", G(" @{\" xy \" link Main} c"), 3, 180);
    page("empty", G("a@{\"\" link Main}b"), 3, 180);
    page("alink", G("@{\"xy\" alink Main} @{\"q\" alink Main}"), 3, 180);
    page("system", G("@{\"s\" system \"x\"} @{\"r\" rx \"x\"} @{\"rs\" rxs \"x\"}"), 3, 180);
    page("close", G("@{\"c\" close} @{\"q\" quit} @{\"b\" beep}"), 3, 180);
    page("guide", G("@{\"g\" guide foo} @{\"u\" unknown}"), 3, 180);
    page("no command", G("@{\"g\"} b"), 3, 180);
    page("bold link", G("@{b}@{\"g\" link Main}@{ub}h"), 3, 180);
    page("adjacent", G("@{\"a\" link Main}@{\"b\" link Main}"), 3, 180);
    page("lines", G("@{\"a\" link Main}\n@{\"b\" link Main}\n@{\"c\" link Main}"), 3, 180);
    page("quoted node", G("@{\"a\" link \"Main\"}"), 3, 180);
    page("broken", G("@{\"a\" link Main\nb"), 3, 180);
    return guide_close(NULL);
}
