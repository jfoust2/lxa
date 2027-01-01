/*
 * Probe (Phase 253): a sound object in a window - layout messages, the
 * size of its picture, scrolling attributes and a click that plays it
 * (after which 3.1's gadget has lost GFLG_RELSPECIAL: not shown).
 * rdd: time 60
 */
#include "sndplay.h"
#include "dtwin.h"
#include <devices/input.h>
#include <devices/inputevent.h>

static struct Screen *scr;
static struct IOStdReq *inp;
/* only where something is drawn: lxa has its own picture */
static void picture(const char *what, int x0, int y0, int x1, int y1)
{
    int x, y, l = 999, r = -1, u = 999, d = -1;
    for (y = y0; y < y1; y++) for (x = x0; x < x1; x++)
        if (ReadPixel(&scr->RastPort, x, y)) { if (x < l) l = x; if (x > r) r = x; if (y < u) u = y; if (y > d) d = y; }
    probe_s(what);
    if (r < 0) { probe_s(": nothing drawn\n"); return; }
    probe_s(": drawn from "); probe_dec(l); probe_ch(','); probe_dec(u); probe_s(" to "); probe_dec(r); probe_ch(','); probe_dec(d); probe_ch('\n');
}
static void event(int cl, int code, int x, int y)
{
    static struct IEPointerPixel pp; static struct InputEvent ev;
    ev.ie_Class = cl; ev.ie_Code = code; ev.ie_Qualifier = 0; ev.ie_NextEvent = NULL;
    if (cl == IECLASS_NEWPOINTERPOS) { ev.ie_SubClass = IESUBCLASS_PIXEL; pp.iepp_Screen = scr; pp.iepp_Position.X = x; pp.iepp_Position.Y = y; ev.ie_EventAddress = (APTR)&pp; }
    else { ev.ie_SubClass = 0; ev.ie_X = ev.ie_Y = 0; }
    inp->io_Command = IND_WRITEEVENT; inp->io_Flags = 0; inp->io_Length = sizeof(ev); inp->io_Data = (APTR)&ev; DoIO((struct IORequest *)inp); Delay(4);
}

int main(void)
{
    static UWORD pens[] = { ~0 };
    static struct TagItem st[] = { { SA_Width, 320 }, { SA_Height, 200 }, { SA_Depth, 3 }, { SA_SharePens, 1 }, { SA_Pens, (ULONG)pens }, { TAG_DONE } };
    struct TagItem t[16];
    Object *o;
    int i = 0;

    if (!dt_open() || !record_on()) return 0;
    inp = (struct IOStdReq *)CreateIORequest(CreateMsgPort(), sizeof(*inp)); OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)inp, 0);
    scr = OpenScreenTagList(NULL, st); if (!scr) return 0;
    t[0].ti_Tag = WA_CustomScreen; t[0].ti_Data = (ULONG)scr; t[1].ti_Tag = WA_Left; t[1].ti_Data = 0; t[2].ti_Tag = WA_Top; t[2].ti_Data = 20;
    t[3].ti_Tag = WA_Width; t[3].ti_Data = 200; t[4].ti_Tag = WA_Height; t[4].ti_Data = 120; t[5].ti_Tag = WA_IDCMP; t[5].ti_Data = IDCMP_IDCMPUPDATE | IDCMP_GADGETUP | IDCMP_GADGETDOWN;
    t[6].ti_Tag = WA_Flags; t[6].ti_Data = WFLG_DRAGBAR | WFLG_ACTIVATE; t[7].ti_Tag = TAG_DONE;
    w = OpenWindowTagList(NULL, t); if (!w) return 0;
    svx("RAM:a.8svx", 1000, 0, 0, 8000, 1, 0, 0x10000, 1000, 0);
    t[i].ti_Tag = GA_Left; t[i++].ti_Data = 16; t[i].ti_Tag = GA_Top; t[i++].ti_Data = 30;
    t[i].ti_Tag = GA_Width; t[i++].ti_Data = 100; t[i].ti_Tag = GA_Height; t[i++].ti_Data = 50;
    t[i].ti_Tag = GA_ID; t[i++].ti_Data = 5; t[i].ti_Tag = GA_RelVerify; t[i++].ti_Data = TRUE; t[i].ti_Tag = GA_Immediate; t[i++].ti_Data = TRUE;
    t[i].ti_Tag = ICA_TARGET; t[i++].ti_Data = ICTARGET_IDCMP; t[i].ti_Tag = TAG_DONE;
    o = NewDTObjectA((APTR)"RAM:a.8svx", t); P_NULL("object", o); if (!o) return 0;
    state(o);
    P_LONG("AddDTObject", AddDTObject(w, NULL, o, -1)); messages("added", 50); state(o); picture("before refresh", 12, 46, 120, 104);
    RefreshDTObjectA(o, w, NULL, NULL); messages("refreshed", 50); state(o); picture("drawn", 12, 46, 120, 104); show("so far");
    P_LONG("TopVert 5", set1(o, DTA_TopVert, 5, DTA_TopHoriz, 7)); messages("after", 20); state(o); picture("scrolled", 12, 46, 120, 104);
    set1(o, DTA_TopVert, 0, DTA_TopHoriz, 0);
    event(IECLASS_NEWPOINTERPOS, IECODE_NOBUTTON, 40, 70); event(IECLASS_RAWMOUSE, IECODE_LBUTTON, 0, 0); messages("button down", 10); picture("held", 12, 46, 120, 104);
    event(IECLASS_RAWMOUSE, IECODE_LBUTTON | IECODE_UP_PREFIX, 0, 0); messages("button up", 40); show("click"); picture("released", 12, 46, 120, 104);
    event(IECLASS_NEWPOINTERPOS, IECODE_NOBUTTON, 110, 95); event(IECLASS_RAWMOUSE, IECODE_LBUTTON, 0, 0); event(IECLASS_RAWMOUSE, IECODE_LBUTTON | IECODE_UP_PREFIX, 0, 0); messages("click beside the picture", 40); show("click");
    P_LONG("bigger", set1(o, GA_Width, 150, GA_Height, 60)); RefreshDTObjectA(o, w, NULL, NULL); messages("bigger", 40); picture("bigger", 12, 46, 172, 114);
    P_LONG("small", set1(o, GA_Width, 30, GA_Height, 12)); SetRast(w->RPort, 0); RefreshDTObjectA(o, w, NULL, NULL); messages("small", 40); picture("small", 12, 46, 120, 104);
    P_LONG("RemoveDTObject", RemoveDTObject(w, o)); DisposeDTObject(o); show("disposed");
    CloseWindow(w); CloseScreen(scr); record_off(); dt_close();
    return 0;
}
