/*
 * Probe: the pen fields (PlanePick = IA_FGPen, PlaneOnOff = IA_BGPen) of
 * new image-class objects made without pen tags, and with IA_FGPen 3.
 * ToolMaker programs and system requesters carry frameiclass images whose
 * PlanePick is 0 on AmigaOS 3.1.
 */
#include <intuition/intuition.h>
#include <intuition/imageclass.h>
#include <intuition/classes.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include "probe.h"

struct Library *IntuitionBase;

static void one(const char *cls, struct DrawInfo *dri, ULONG tag, ULONG data)
{
    struct Image *im = (struct Image *)NewObject(NULL, (STRPTR)cls, IA_Width, 30, IA_Height, 12,
                                                 SYSIA_DrawInfo, (ULONG)dri, SYSIA_Which, DEPTHIMAGE, tag, data, TAG_END);

    probe_s("  "); probe_s(cls); probe_s(tag == TAG_IGNORE ? "" : " IA_FGPen 3");
    if (!im) { probe_s(": no object\n"); return; }
    probe_s(": PlanePick "); probe_dec(im->PlanePick); probe_s(" PlaneOnOff "); probe_dec(im->PlaneOnOff);
    probe_s(" Depth "); probe_dec(im->Depth); probe_ch('\n');
    DisposeObject(im);
}

int main(void)
{
    static const char *cls[] = { "imageclass", "frameiclass", "fillrectclass", "itexticlass", "sysiclass", NULL };
    struct Screen *s;
    struct DrawInfo *dri;
    int i;

    IntuitionBase = OpenLibrary((STRPTR)"intuition.library", 37);
    P_SECTION("pens of new image objects");
    if ((s = LockPubScreen(NULL)))
    {
        dri = GetScreenDrawInfo(s);
        for (i = 0; cls[i]; i++)
        {
            one(cls[i], dri, TAG_IGNORE, 0);
            one(cls[i], dri, IA_FGPen, 3);
        }
        probe_s("  sysiclass PlanePick/PlaneOnOff by SYSIA_Which:");
        for (i = 0; i <= 0x11; i++)
        {
            struct Image *im = (struct Image *)NewObject(NULL, (STRPTR)"sysiclass", SYSIA_DrawInfo, (ULONG)dri,
                                                         SYSIA_Which, i, TAG_END);
            probe_ch(' ');
            if (im) { probe_dec(im->PlanePick); probe_ch('/'); probe_dec(im->PlaneOnOff); DisposeObject(im); }
            else probe_ch('-');
        }
        probe_ch('\n');
        FreeScreenDrawInfo(s, dri);
        UnlockPubScreen(NULL, s);
    }
    probe_flush();
    return 0;
}
