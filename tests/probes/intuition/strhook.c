/*
 * Probe: keys in an active string gadget - the gadget's EditHook
 * (StringExtend, SGH_KEY) and the window's menu shortcuts.  asl.library's
 * file requester uses both: cursor up and down in the File gadget walk
 * through the list, and Amiga-N picks its menu while the gadget is active.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/intuition.h>
#include <intuition/sghooks.h>
#include <graphics/text.h>
#include <utility/hooks.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;
static struct IOStdReq *in;

struct rec { ULONG cmd; UWORD raw, code, op; ULONG act, modes; WORD pos, num, opos, onum; char work[20], prev[20]; };
static struct rec recs[40];
static volatile int nrec;

static ULONG hookfn(register struct Hook *h __asm("a0"), register struct SGWork *sg __asm("a2"), register ULONG *msg __asm("a1"))
{
    struct rec *r = &recs[nrec < 39 ? nrec++ : 39];

    r->cmd = *msg;
    r->raw = sg->IEvent ? sg->IEvent->ie_Code : 0xffff;
    r->code = sg->Code; r->op = sg->EditOp; r->act = sg->Actions; r->modes = sg->Modes;
    r->pos = sg->BufferPos; r->num = sg->NumChars;
    r->opos = sg->StringInfo->BufferPos; r->onum = sg->StringInfo->NumChars;
    strncpy(r->work, (char *)sg->WorkBuffer, 19);
    strncpy(r->prev, (char *)sg->PrevBuffer, 19);
    if (*msg != SGH_KEY)
        return 0;
    if (sg->Code == 'z')                                    /* refuse */
        sg->Actions &= ~SGA_USE;
    if (sg->Code == 'c' && sg->EditOp == EO_INSERTCHAR)     /* change */
        sg->WorkBuffer[sg->BufferPos - 1] = 'C';
    if (r->raw == 0x4c)                                     /* cursor up ends, the event goes on */
        sg->Actions = SGA_END | SGA_REUSE;
    if (sg->Code == 'e') {                                  /* ends with a code */
        sg->Actions |= SGA_END;
        sg->Code = 77;
    }
    return ~0UL;
}

static UBYTE buf1[32] = "one", undo1[32], work1[32], buf2[32] = "two", undo2[32];
static struct TextFont *font;
static struct Hook hook;
static struct StringExtend ext = { NULL, { 1, 0 }, { 1, 0 }, 0, &hook, work1 };
static struct StringInfo si1 = { buf1, undo1, 3, 32 }, si2 = { buf2, undo2, 0, 32 };
static struct Gadget g2 = { NULL, 20, 50, 120, 8, GFLG_GADGHCOMP | GFLG_TABCYCLE, GACT_RELVERIFY, GTYP_STRGADGET, NULL, NULL, NULL, 0, (APTR)&si2, 2, NULL };
static struct Gadget g1 = { &g2, 20, 30, 120, 8, GFLG_GADGHCOMP | GFLG_TABCYCLE, GACT_RELVERIFY | GACT_STRINGEXTEND, GTYP_STRGADGET, NULL, NULL, NULL, 0, (APTR)&si1, 1, NULL };

static struct IntuiText t1 = { 0, 1, JAM2, 2, 1, NULL, (UBYTE *)"Next" }, t2 = { 0, 1, JAM2, 2, 1, NULL, (UBYTE *)"Ex" }, t3 = { 0, 1, JAM2, 2, 1, NULL, (UBYTE *)"Quit" };
static struct MenuItem m3 = { NULL, 0, 20, 90, 10, ITEMTEXT | ITEMENABLED | COMMSEQ | HIGHCOMP, 0, (APTR)&t3, NULL, 'Q' };
static struct MenuItem m2 = { &m3, 0, 10, 90, 10, ITEMTEXT | ITEMENABLED | COMMSEQ | HIGHCOMP, 0, (APTR)&t2, NULL, 'X' };
static struct MenuItem m1 = { &m2, 0, 0, 90, 10, ITEMTEXT | ITEMENABLED | COMMSEQ | HIGHCOMP, 0, (APTR)&t1, NULL, 'N' };
static struct Menu menu = { NULL, 0, 0, 60, 10, MENUENABLED, (BYTE *)"Menu", &m1 };
static struct Window *w;

static void key(UWORD code, UWORD qual)
{
    static struct InputEvent ie;
    WORD i;

    for (i = 0; i < 2; i++) {
        memset(&ie, 0, sizeof(ie));
        ie.ie_Class = IECLASS_RAWKEY;
        ie.ie_Code = code | (i ? IECODE_UP_PREFIX : 0);
        ie.ie_Qualifier = qual;
        in->io_Command = IND_WRITEEVENT; in->io_Data = &ie; in->io_Length = sizeof(ie);
        DoIO((struct IORequest *)in);
    }
    Delay(6);
}

static void result(const char *what)
{
    struct IntuiMessage *im;
    int i;

    probe_s(what); probe_s(":\n");
    for (i = 0; i < nrec; i++) {
        struct rec *r = &recs[i];
        probe_s("  hook "); probe_dec(r->cmd); probe_s(" raw "); probe_hex(r->raw, 2); probe_s(" code "); probe_dec(r->code);
        probe_s(" op "); probe_dec(r->op); probe_s(" act "); probe_hex(r->act, 2); probe_s(" modes "); probe_hex(r->modes, 2);
        probe_s(" pos "); probe_dec(r->pos); probe_s(" num "); probe_dec(r->num);
        probe_s(" (si "); probe_dec(r->opos); probe_ch(' '); probe_dec(r->onum); probe_s(") ["); probe_s(r->work); probe_s("] was ["); probe_s(r->prev); probe_s("]\n");
    }
    nrec = 0; memset(recs, 0, sizeof(recs));
    while ((im = (struct IntuiMessage *)GetMsg(w->UserPort)) != NULL) {
        probe_s("  message ");
        probe_s(im->Class == IDCMP_RAWKEY ? "RAWKEY" : im->Class == IDCMP_GADGETUP ? "GADGETUP" : im->Class == IDCMP_MENUPICK ? "MENUPICK" : "other");
        probe_ch(' '); probe_hex(im->Code, 4);
        if (im->Class == IDCMP_GADGETUP) { probe_s(" id "); probe_dec(((struct Gadget *)im->IAddress)->GadgetID); }
        probe_ch('\n');
        ReplyMsg((struct Message *)im);
    }
    probe_s("  one ["); probe_s((char *)buf1); probe_s("] "); probe_dec(si1.BufferPos);
    probe_s(g1.Flags & GFLG_SELECTED ? " active" : " -"); probe_s(" two ["); probe_s((char *)buf2); probe_s("]");
    probe_s(g2.Flags & GFLG_SELECTED ? " active\n" : " -\n");
}

int main(void)
{
    struct MsgPort *port = CreatePort(NULL, 0);
    static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };

    IntuitionBase = OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    in = (struct IOStdReq *)CreateExtIO(port, sizeof(struct IOStdReq));
    if (!IntuitionBase || !GfxBase || !in || OpenDevice("input.device", 0, (struct IORequest *)in, 0))
        return 20;
    font = OpenFont(&ta);
    ext.Font = font;
    si1.Extension = &ext;
    hook.h_Entry = (ULONG (*)())hookfn;
    w = OpenWindowTags(NULL, WA_Left, 0, WA_Top, 20, WA_Width, 200, WA_Height, 80, WA_Gadgets, (ULONG)&g1,
                       WA_Flags, WFLG_ACTIVATE | WFLG_DRAGBAR, WA_IDCMP, IDCMP_RAWKEY | IDCMP_GADGETUP | IDCMP_MENUPICK, TAG_END);
    if (!w)
        return 20;
    SetMenuStrip(w, &menu);
    Delay(10);

    P_SECTION("string gadget without a hook");
    ActivateGadget(&g2, w, NULL); Delay(5); result("activated");
    key(0x36, IEQUALIFIER_RCOMMAND); result("Amiga-N, a menu shortcut");
    ActivateGadget(&g2, w, NULL); Delay(5);
    key(0x20, IEQUALIFIER_RCOMMAND); result("Amiga-A, no shortcut");
    ActivateGadget(&g2, w, NULL); Delay(5);
    key(0x32, IEQUALIFIER_RCOMMAND); result("Amiga-X, a shortcut and an editing key");
    key(0x10, IEQUALIFIER_RCOMMAND); result("Amiga-Q, a shortcut and an editing key");
    key(0x4c, 0); result("cursor up");
    key(0x50, 0); result("F1");
    key(0x5f, 0); result("Help");
    key(0x45, 0); result("Esc");
    ActivateGadget(&g2, w, NULL); Delay(5);
    key(0x42, 0); result("Tab");

    P_SECTION("string gadget with an EditHook");
    ActivateGadget(&g1, w, NULL); Delay(5); result("activated");
    key(0x20, 0); result("a");
    key(0x35, IEQUALIFIER_LSHIFT); result("B");
    key(0x33, 0); result("c, the hook makes it C");
    key(0x31, 0); result("z, the hook clears SGA_USE");
    key(0x4f, 0); result("cursor left");
    key(0x4f, IEQUALIFIER_LSHIFT); result("shift cursor left");
    key(0x4e, 0); result("cursor right");
    key(0x41, 0); result("backspace");
    key(0x46, 0); result("Del");
    key(0x4d, 0); result("cursor down");
    key(0x50, 0); result("F1");
    key(0x5f, 0); result("Help");
    key(0x36, IEQUALIFIER_RCOMMAND); result("Amiga-N");
    ActivateGadget(&g1, w, NULL); Delay(5);
    key(0x32, IEQUALIFIER_RCOMMAND); result("Amiga-X");
    key(0x10, IEQUALIFIER_RCOMMAND); result("Amiga-Q");
    key(0x4c, 0); result("cursor up, the hook ends with SGA_REUSE");
    ActivateGadget(&g1, w, NULL); Delay(5); result("activated");
    key(0x12, 0); result("e, the hook ends with code 77");
    ActivateGadget(&g1, w, NULL); Delay(5); result("activated");
    key(0x44, 0); result("Return");
    ActivateGadget(&g1, w, NULL); Delay(5); result("activated");
    key(0x45, 0); result("Esc");
    ActivateGadget(&g1, w, NULL); Delay(5); result("activated");
    key(0x42, 0); result("Tab");

    P_SECTION("GACT_LONGINT");
    g2.Activation |= GACT_LONGINT;
    strcpy((char *)buf2, "12"); si2.BufferPos = 2;
    ActivateGadget(&g2, w, NULL); Delay(5); result("activated");
    key(0x20, 0); result("a");
    key(0x05, 0); result("5");
    key(0x0b, 0); result("-");
    key(0x4f, IEQUALIFIER_LSHIFT); key(0x0b, 0); result("- at the start");
    key(0x40, 0); result("space");
    key(0x41, IEQUALIFIER_RSHIFT); result("shift backspace at 1");
    key(0x46, IEQUALIFIER_RSHIFT); result("shift Del");
    key(0x43, 0); result("Enter"); probe_s("LongInt "); probe_dec(si2.LongInt); probe_ch('\n');

    ClearMenuStrip(w);
    CloseWindow(w);
    CloseDevice((struct IORequest *)in);
    probe_flush();
    return 0;
}
