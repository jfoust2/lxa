/*
 * Probe (Phase 254): word wrap, indentation and justification in guides.
 * rdd: time 90
 */
#include <devices/input.h>
#include <devices/inputevent.h>
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"
#include "guide.h"

static struct TagItem t[] = { { GA_Left, 8 }, { GA_Top, 14 }, { GA_Width, 250 }, { GA_Height, 96 }, { GA_ID, 5 }, { GA_RelVerify, TRUE }, { GA_Immediate, TRUE }, { ICA_TARGET, ICTARGET_IDCMP }, { TAG_DONE } };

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
    picture(" page", 8, 40, 8 + cols, 40 + rows * 10);
    RemoveDTObject(w, o); DisposeDTObject(o);
    SetAPen(w->RPort, 0); RectFill(w->RPort, 4, 12, 262, 112);
}
#define G(body) "@database t\n@help Main\n@node Main\n" body "\n@endnode\n"
#define N(head, body) "@database t\n@help Main\n" head "\n@node Main\n" body "\n@endnode\n"

int main(void)
{
    guide_open(t, NULL, 270, 116);
    page("none", G("one two three four five six seven eight nine ten"), 5, 250);
    page("wordwrap", N("@wordwrap", "one two three four five six seven eight nine ten\neleven\n\ntwelve"), 5, 250);
    page("smartwrap", N("@smartwrap", "one two three four five six seven eight nine ten\neleven\n\ntwelve\n\n"), 5, 250);
    page("node wordwrap", N("@remark", "@wordwrap\none two three four five six seven eight nine ten"), 5, 250);
    page("node smartwrap", N("@remark", "@smartwrap\none two\nthree four five six seven eight nine ten\n\n"), 5, 250);
    page("wrap link", N("@wordwrap", "one two three four five six @{\"seven eight\" link Main} nine ten"), 5, 250);
    page("lindent", N("@wordwrap", "@{lindent 4}one two three four five six seven eight nine ten"), 5, 250);
    page("pari", N("@wordwrap", "@{pari 4}one two three four five six seven eight nine ten\neleven"), 5, 250);
    page("pari lindent", N("@smartwrap", "@{lindent 4}@{pari -2}one two three four five six seven eight nine ten@{par}eleven@{pard}twelve\n\n"), 5, 250);
    page("paragraphs", N("@smartwrap", "@{lindent 4}@{pari -2}one\ntwo\n\nthree four five six seven eight nine ten\n\neleven\n\n"), 5, 250);
    page("paragraph lines", N("@wordwrap", "@{lindent 4}@{pari -2}one\ntwo\n\nthree@{par}four@{line}five"), 5, 250);
    page("bold wrap", N("@wordwrap", "one two three four five six @{b}seven eight@{ub} nine ten"), 5, 250);
    page("jcenter", G("@{jcenter}mid\nnext\n@{jleft}l"), 5, 250);
    page("jright", G("@{jright}end\nnext@{jleft}l"), 5, 250);
    page("settabs", G("@{settabs 4 12}a\tb\tc\td"), 5, 250);
    page("tab node", G("@tab 4\na\tb\tc"), 5, 250);
    page("tab command", G("a@{tab}b@{tab}c"), 5, 250);
    page("smart line", N("@smartwrap", "one@{line}two\nthree\n\n\nfour\n\n"), 5, 250);
    return guide_close(NULL);
}
