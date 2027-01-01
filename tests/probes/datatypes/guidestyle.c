/*
 * Probe (Phase 254): the formatting commands within a line of a guide.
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
    page("plain", G("a b"), 3, 220);
    page("bold", G("a@{b}b@{ub}c"), 3, 220);
    page("italic", G("a@{i}bcd@{ui}e"), 3, 220);
    page("nested", G("a@{b}b@{i}c@{u}d@{plain}e"), 3, 220);
    page("fg", G("@{fg shine}a@{fg shadow}b@{fg fill}c@{fg filltext}d@{fg background}e@{fg highlight}f@{fg text}g"), 3, 220);
    page("bg", G("@{bg shine}a@{bg shadow}b@{bg fill}c@{bg filltext}d@{bg background}e@{bg highlight}f@{bg text}g@{bg back}h"), 3, 220);
    page("unknown", G("a@{nonsense}b@{b c\n"), 3, 220);
    page("upper", G("a@{B}b@{UB}c@{FG SHINE}d"), 3, 220);
    page("at", G("a@b @ c\\@{b}d \\\\ e\\f"), 3, 220);
    page("code", G("@{code}a  b\nc"), 3, 220);
    page("line", G("a@{line}b"), 3, 220);
    page("par", G("a@{par}b"), 3, 220);
    page("amigaguide", G("x@{amigaguide}y"), 3, 220);
    page("esc", G("a\033[1mb\033[0mc"), 3, 220);
    page("tab", G("a\tb\t\tc"), 3, 220);
    return guide_close(NULL);
}
