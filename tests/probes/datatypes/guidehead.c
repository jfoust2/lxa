/*
 * Probe (Phase 254): the commands outside a line of a guide, its size and its pages.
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
    wr("RAM:e.txt", "em\nbed @{b}x\n", -1);
    page("font", G("@font topaz.font 9\nab\ncd"), 4, 200);
    page("font bad", G("@font nofont.font 9\nab"), 4, 200);
    page("remark", G("a\n@remark hidden\nb\n@rem hidden\nc"), 4, 200);
    page("unknown", G("a\n@nonsense here\nb"), 4, 200);
    page("title", G("@title \"Other\"\nab"), 4, 200);
    page("no end", N("", "a\n@node b\nc"), 4, 200);
    page("at in text", G("a\n@@b\n@ c\n@{b}d"), 4, 200);
    page("width", N("@width 20\n@height 5", "one two three four five six seven eight nine"), 4, 200);
    page("prop", G("@proportional\nab il"), 4, 200);
    page("keywords", G("@keywords a b\nx"), 4, 200);
    page("embed", G("a\n@embed RAM:none\nb"), 4, 200);
    page("embed file", G("a\n@embed RAM:e.txt\nb"), 4, 200);
    {
        static const WORD hh[] = { 20, 24, 25, 26, 27, 30, 35, 36, 37, 40, 45, 46, 47, 60, 90 };
        int i;
        wr("RAM:t.guide", G("1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12"), -1);
        for (i = 0; i < (int)(sizeof(hh) / sizeof(hh[0])); i++)
        {
            ULONG v = 0, h = 0, n = 0; Object *o;
            t[3].ti_Data = hh[i];
            if (!(o = NewDTObjectA((APTR)"RAM:t.guide", t))) continue;
            AddDTObject(w, NULL, o, -1); ready(); RefreshDTObjectA(o, w, NULL, NULL); Delay(5);
            get1(o, DTA_VisibleVert, &v); get1(o, DTA_VisibleHoriz, &h); get1(o, DTA_TotalVert, &n);
            probe_s("height "); probe_dec(hh[i]); probe_s(" visible "); probe_dec(v); probe_ch('x'); probe_dec(h); probe_s(" of "); probe_dec(n); hash("");
            RemoveDTObject(w, o); DisposeDTObject(o);
            SetAPen(w->RPort, 0); RectFill(w->RPort, 4, 12, 512, 112);
        }
    }
    return guide_close(NULL);
}
