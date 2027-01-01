/*
 * Probe (Phase 254): how the size of a guide's object becomes visible lines,
 * and where the button row goes.
 * rdd: time 90
 */
#include <devices/input.h>
#include <devices/inputevent.h>
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"
#include "guide.h"

static struct TagItem t[] = { { GA_Left, 8 }, { GA_Top, 14 }, { GA_Width, 500 }, { GA_Height, 96 }, { GA_ID, 5 }, { GA_RelVerify, TRUE }, { GA_Immediate, TRUE }, { ICA_TARGET, ICTARGET_IDCMP }, { TAG_DONE } };

static const char file[] = "@database t\n@help Main\n@node Main\n1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n@endnode\n";

int main(void)
{
    static const WORD bx[][4] = { { 8, 14, 500, 90 }, { 8, 12, 500, 90 }, { 8, 20, 500, 90 }, { 8, 30, 500, 90 }, { 8, 20, 500, 60 }, { 20, 20, 494, 90 }, { 20, 20, 493, 90 }, { 20, 20, 492, 90 }, { 20, 20, 400, 90 }, { 20, 20, 300, 90 }, { 20, 20, 170, 90 }, { 20, 20, 100, 110 } };
    int i, x, y;

    guide_open(t, NULL, 540, 150);
    wr("RAM:t.guide", file, -1);
    for (i = 0; i < 12; i++)
    {
        ULONG v = 0, h = 0, r; Object *o;
        t[0].ti_Data = bx[i][0]; t[1].ti_Data = bx[i][1]; t[2].ti_Data = bx[i][2]; t[3].ti_Data = bx[i][3];
        if (!(o = NewDTObjectA((APTR)"RAM:t.guide", t))) continue;
        AddDTObject(w, NULL, o, -1); r = ready(); RefreshDTObjectA(o, w, NULL, NULL); Delay(5);
        get1(o, DTA_VisibleVert, &v); get1(o, DTA_VisibleHoriz, &h);
        probe_s("box"); for (x = 0; x < 4; x++) { probe_ch(' '); probe_dec(bx[i][x]); } probe_s(r == 1 ? " visible " : " not ready "); probe_dec(v); probe_ch('x'); probe_dec(h); hash("");
        /* rows and columns with something in them */
        probe_s("  rows:"); for (y = 12; y < 148; y++) { int c = 0, e = 0, q; for (x = 4; x < 536; x++) { q = px(x, y); if (q) { if (!c) c = x; e = x; } } if (c) { probe_ch(' '); probe_dec(y); probe_ch(':'); probe_dec(c); probe_ch('-'); probe_dec(e); } }
        probe_ch('\n');
        RemoveDTObject(w, o); DisposeDTObject(o);
        SetAPen(w->RPort, 0); RectFill(w->RPort, 4, 12, 535, 147);
    }
    return guide_close(NULL);
}
