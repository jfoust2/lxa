/*
 * Probe: SetPointer() and ClearPointer() in the Window structure and in
 * IntuitionBase's active window, SetWindowPointerA() with a busy pointer.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/pointerclass.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <inline/exec.h>
#include <inline/intuition.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;
extern struct IntuitionBase *IntuitionBase;

static UWORD *img;

static void show(const char *t, struct Window *w)
{
    probe_s(t);
    probe_s(": ");
    probe_s(!w->Pointer ? "none" : w->Pointer == img ? "own" : "system");
    probe_ch(' '); probe_dec(w->PtrHeight);
    probe_ch(' '); probe_dec(w->PtrWidth);
    probe_ch(' '); probe_dec(w->XOffset);
    probe_ch(' '); probe_dec(w->YOffset);
    probe_ch('\n');
}

int main(void)
{
    struct TagItem busy[] = { { WA_BusyPointer, TRUE }, { TAG_DONE, 0 } }, none[] = { { TAG_DONE, 0 } };
    struct TagItem tags[] = { { WA_Left, 20 }, { WA_Top, 20 }, { WA_Width, 200 }, { WA_Height, 60 }, { WA_Activate, TRUE }, { TAG_DONE, 0 } };
    struct Window *w;

    img = AllocMem(100, MEMF_CHIP | MEMF_CLEAR);
    img[2] = 0xff00;
    w = OpenWindowTagList(NULL, tags);
    show("new window", w);
    SetPointer(w, img, 8, 16, -3, -4); show("SetPointer", w);
    SetPointer(w, img, 20, 40, 5, 300); show("SetPointer large", w);
    SetPointer(w, img, 0, 0, 0, 0); show("SetPointer empty", w);
    ClearPointer(w); show("ClearPointer", w);
    SetPointer(w, img, 8, 16, -3, -4);
    SetWindowPointerA(w, busy); show("busy", w);
    SetPointer(w, img, 8, 16, -1, -1); show("SetPointer", w);
    SetWindowPointerA(w, none); show("SetWindowPointerA none", w);
    CloseWindow(w);
    FreeMem(img, 100);
    return 0;
}
