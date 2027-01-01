/*
 * Probe (Phase 254): the mouse on a guide's links, buttons and text, the
 * fields, and what is copied and written.
 * rdd: time 120
 */
#include <devices/input.h>
#include <devices/inputevent.h>
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"
#include "guide.h"

static struct TagItem t[] = { { GA_Left, 8 }, { GA_Top, 14 }, { GA_Width, 500 }, { GA_Height, 96 }, { GA_ID, 5 }, { GA_RelVerify, TRUE }, { GA_Immediate, TRUE }, { ICA_TARGET, ICTARGET_IDCMP }, { TAG_DONE } };

#include <devices/clipboard.h>
static const char file[] =
"@database t\n@help Main\n@index Main\n@node Main\nab @{\"link\" link two} cd\n@{b}bold@{ub} row @{\"second\" link two}\n\nlast one\n@endnode\n@node two \"Two\"\ntwo\n@endnode\n";

static void saved(Object *o, ULONG mode, const char *what)
{
    struct dtWrite m; BPTR f = Open((STRPTR)"RAM:out", MODE_NEWFILE); LONG n;
    m.MethodID = DTM_WRITE; m.dtw_GInfo = NULL; m.dtw_FileHandle = f; m.dtw_Mode = mode; m.dtw_AttrList = NULL;
    probe_s(what); probe_ch(' '); probe_dec(DoDTMethodA(o, w, NULL, (Msg)&m)); Close(f);
    f = Open((STRPTR)"RAM:out", MODE_OLDFILE); n = Read(f, fbuf, sizeof fbuf); Close(f);
    probe_s(" length "); probe_dec(n); probe_ch(' '); quoted((UBYTE *)fbuf, n > 300 ? 300 : n); probe_ch('\n');
}
static ULONG general(Object *o, ULONG id) { struct dtGeneral g; g.MethodID = id; g.dtg_GInfo = NULL; return DoDTMethodA(o, w, NULL, (Msg)&g); }
static void copied(Object *o)
{
    struct MsgPort *p = CreateMsgPort(); struct IOClipReq *c = (struct IOClipReq *)CreateIORequest(p, sizeof(*c));
    if (!OpenDevice((STRPTR)"clipboard.device", 0, (struct IORequest *)c, 0))
    {
        c->io_Command = CMD_WRITE; c->io_Data = (STRPTR)"none"; c->io_Length = 4; c->io_Offset = 0; c->io_ClipID = 0; DoIO((struct IORequest *)c); c->io_Command = CMD_UPDATE; DoIO((struct IORequest *)c);
        probe_s("  copy "); probe_dec(general(o, DTM_COPY));
        c->io_Command = CMD_READ; c->io_Data = (STRPTR)fbuf; c->io_Length = 400; c->io_Offset = 0; c->io_ClipID = 0; DoIO((struct IORequest *)c);
        probe_ch(' '); quoted((UBYTE *)fbuf, c->io_Actual); probe_ch('\n');
        c->io_Offset = 1000000; DoIO((struct IORequest *)c);
        CloseDevice((struct IORequest *)c);
    }
    DeleteIORequest((struct IORequest *)c); DeleteMsgPort(p);
}
static void dom_(Object *o) { struct Rectangle *r = NULL; ULONG n = get1(o, DTA_SelectDomain, (ULONG *)&r); probe_s("  selected "); probe_dec(n); if (r) { probe_ch(' '); probe_dec(r->MinX); probe_ch(','); probe_dec(r->MinY); probe_ch('-'); probe_dec(r->MaxX); probe_ch(','); probe_dec(r->MaxY); } probe_ch('\n'); }

int main(void)
{
    Object *o = guide_open(t, file, 520, 116);
    struct DTSpecialInfo *si;
    int i;

    if (!o) return 0;
    AddDTObject(w, NULL, o, -1); ready(); RefreshDTObjectA(o, w, NULL, NULL); Delay(5);
    saved(o, DTWM_IFF, "iff"); saved(o, DTWM_RAW, "raw"); copied(o);
    picture("page", 8, 14, 200, 70);
    P_SECTION("a link pressed, left, entered, left and released");
    to(45, 35); button(1); picture("pressed", 8, 29, 90, 41); messages("down", 10);
    to(45, 80); picture("left", 8, 29, 90, 41); to(45, 35); picture("entered", 8, 29, 90, 41); to(45, 80); button(0); messages("released", 20); picture("released", 8, 29, 90, 41);
    P_SECTION("a button pressed, left and released");
    to(130, 20); button(1); picture("pressed", 88, 14, 176, 28); to(130, 80); picture("left", 88, 14, 176, 28); button(0); messages("released", 20);
    to(50, 20); button(1); picture("disabled", 8, 14, 50, 28); button(0); messages("released", 20);
    P_SECTION("fields");
    for (i = 0; i < 3; i++) { P_LONG("next", trigger(o, STM_NEXT_FIELD, NULL)); messages("", 5); hash("  window"); }
    for (i = 0; i < 3; i++) { P_LONG("prev", trigger(o, STM_PREV_FIELD, NULL)); messages("", 5); hash("  window"); }
    P_SECTION("marking text");
    to(20, 65); button(1); to(60, 65); button(0); messages("drag", 20); dom_(o); hash("  window");
    si = (struct DTSpecialInfo *)((struct Gadget *)o)->SpecialInfo; probe_s("si_Flags "); probe_hex(si->si_Flags, 8); probe_ch('\n');
    return guide_close(o);
}
