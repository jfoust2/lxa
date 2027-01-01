/*
 * Probe (Phase 254): how much fits in a wrapped line of a guide.
 * rdd: time 90
 */
#include <devices/input.h>
#include <devices/inputevent.h>
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"
#include "guide.h"

static struct TagItem t[] = { { GA_Left, 8 }, { GA_Top, 14 }, { GA_Width, 250 }, { GA_Height, 96 }, { GA_ID, 5 }, { GA_RelVerify, TRUE }, { GA_Immediate, TRUE }, { ICA_TARGET, ICTARGET_IDCMP }, { TAG_DONE } };


int main(void)
{
    guide_open(t, NULL, 270, 116);
    {
        static const char *text[] = { "one two three four", "one two three four five", "@{lindent 2}one two three four five", "one two @{b}three@{ub} four five", "one two @{\"three\" link Main} four", "one two t@{b}hr@{ub}ee four five", "one\ttwo\tthree" };
        static const char *wraps[] = { "@wordwrap", "@smartwrap" };
        int i, k, width;
        for (i = 0; i < 14; i++)
        {
            char file[400]; const char *p[] = { "@database t\n@help Main\n", wraps[i / 7], "\n@node Main\n", text[i % 7], "\nx\n@endnode\n" }; int n = 0; const char *q;
            for (k = 0; k < 5; k++) for (q = p[k]; *q; q++) file[n++] = *q;
            file[n] = 0; wr("RAM:t.guide", file, -1);
            probe_s(wraps[i / 7]); probe_ch(' '); probe_s(text[i % 7]); probe_ch('\n');
            for (width = 134; width < 198; width += 5)
            {
                Object *o; ULONG h = 0; int r, y, x;
                t[2].ti_Data = width;
                if (!(o = NewDTObjectA((APTR)"RAM:t.guide", t))) continue;
                AddDTObject(w, NULL, o, -1); ready(); RefreshDTObjectA(o, w, NULL, NULL); Delay(2);
                get1(o, DTA_TotalHoriz, &h);
                probe_s("  "); probe_dec(width); probe_s(": "); probe_dec(h);
                for (r = 0; r < 4; r++)
                {
                    int a = 0, b = 0;
                    for (y = 55 + r * 10; y < 65 + r * 10; y++) for (x = 8; x < 8 + width; x++) if (px(x, y)) { if (!a || x < a) a = x; if (x > b) b = x; }
                    if (a) { probe_ch(' '); probe_dec(a - 8); probe_ch('-'); probe_dec(b - 8); } else probe_s(" -");
                }
                probe_ch('\n');
                RemoveDTObject(w, o); DisposeDTObject(o);
                SetAPen(w->RPort, 0); RectFill(w->RPort, 4, 12, 262, 112);
            }
        }
    }
    return guide_close(NULL);
}
