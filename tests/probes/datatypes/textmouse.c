/*
 * Probe (Phase 253): selecting text with the mouse, and which bit planes
 * text.datatype draws into.
 * rdd: time 200
 */
#include <devices/input.h>
#include <devices/inputevent.h>
#include "dtprobe.h"
#include "dtwin.h"
#include "dttext.h"

static struct Screen *scr;
static struct IOStdReq *ireq;
static int pause = 4;

static void send(struct InputEvent *ie)
{
    ireq->io_Command = IND_WRITEEVENT; ireq->io_Data = (APTR)ie; ireq->io_Length = sizeof(*ie);
    DoIO((struct IORequest *)ireq);
    Delay(pause);
}
static void clear(struct InputEvent *ie) { UBYTE *b = (UBYTE *)ie; int i; for (i = 0; i < (int)sizeof *ie; i++) b[i] = 0; }

/* window coordinates */
static void to(int x, int y)
{
    struct InputEvent ie; struct IEPointerPixel pp;
    clear(&ie);
    pp.iepp_Screen = scr; pp.iepp_Position.X = w->LeftEdge + x; pp.iepp_Position.Y = w->TopEdge + y;
    ie.ie_Class = IECLASS_NEWPOINTERPOS; ie.ie_SubClass = IESUBCLASS_PIXEL; ie.ie_Code = IECODE_NOBUTTON; ie.ie_EventAddress = (APTR)&pp;
    send(&ie);
}
static void button(int down, int qual)
{
    struct InputEvent ie;
    clear(&ie);
    ie.ie_Class = IECLASS_RAWMOUSE; ie.ie_Code = down ? IECODE_LBUTTON : IECODE_LBUTTON | IECODE_UP_PREFIX;
    ie.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE | (down ? IEQUALIFIER_LEFTBUTTON : 0) | qual;
    CurrentTime(&ie.ie_TimeStamp.tv_secs, &ie.ie_TimeStamp.tv_micro);
    send(&ie);
}

/* background pen and text pen of every character cell */
static void cells(const char *what, int cols, int rows)
{
    int c, r, x, y;
    probe_s(what); probe_ch('\n');
    for (r = 0; r < rows; r++)
    {
        probe_s("    ");
        for (c = 0; c < cols; c++)
        {
            int bg = ReadPixel(w->RPort, 16 + 8 * c + 7, 30 + 8 * r + 7), fg = -1;
            for (y = 0; y < 8 && fg < 0; y++) for (x = 0; x < 7; x++) { int p = ReadPixel(w->RPort, 16 + 8 * c + x, 30 + 8 * r + y); if (p != bg) { fg = p; break; } }
            probe_hex(bg, 1); if (fg < 0) probe_s("--"); else { probe_ch(' '); probe_hex(fg, 1); } probe_ch(' ');
        }
        probe_ch('\n');
    }
}

static void clip(const char *what)
{
    struct IFFHandle *iff = AllocIFF();
    LONG n = 0;
    probe_s(what); probe_s(" -> ");
    if (iff && (iff->iff_Stream = (ULONG)OpenClipboard(0)))
    {
        InitIFFasClip(iff);
        if (!OpenIFF(iff, IFFF_READ))
        {
            StopChunk(iff, MAKE_ID('F','T','X','T'), MAKE_ID('C','H','R','S'));
            while (ParseIFF(iff, IFFPARSE_SCAN) == 0) { n = ReadChunkBytes(iff, fbuf, 200); quoted((UBYTE *)fbuf, n); probe_ch(' '); }
            CloseIFF(iff);
        }
        CloseClipboard((struct ClipboardHandle *)iff->iff_Stream);
    }
    if (iff) FreeIFF(iff);
    probe_ch('\n');
}

static ULONG general(Object *o, ULONG id) { struct dtGeneral g; g.MethodID = id; g.dtg_GInfo = NULL; return DoDTMethodA(o, w, NULL, (Msg)&g); }

static int marking = 1;
static void selected(Object *o)
{
    struct Rectangle *r = NULL;
    ULONG ws = 0, n = get1(o, DTA_SelectDomain, (ULONG *)&r);
    probe_s("  SelectDomain "); probe_dec(n);
    if (r) { probe_ch(' '); probe_dec(r->MinX); probe_ch(','); probe_dec(r->MinY); probe_ch('-'); probe_dec(r->MaxX); probe_ch(','); probe_dec(r->MaxY); } else probe_s(" NULL");
    get1(o, TDTA_WordSelect, &ws); probe_s(" WordSelect "); if (ws) { int k = 0; while (((UBYTE *)ws)[k]) k++; quoted((UBYTE *)ws, k); } else probe_s("NULL");
    probe_s(" gadget "); probe_hex(((struct Gadget *)o)->Flags & ~GFLG_RELSPECIAL, 4);    /* 3.1 clears that one with the first click */
    probe_s(" si_Flags "); probe_hex(((struct DTSpecialInfo *)((struct Gadget *)o)->SpecialInfo)->si_Flags, 2); probe_ch('\n');
}

static void drag(Object *o, const char *what, int x0, int y0, int x1, int y1)
{
    P_SECTION(what);
    Delay(50);
    /* 3.1's DTM_CLEARSELECTED inverts the text it shows: draw it again */
    general(o, DTM_CLEARSELECTED); RefreshDTObjectA(o, w, NULL, NULL);
    if (marking) ((struct DTSpecialInfo *)((struct Gadget *)o)->SpecialInfo)->si_Flags |= DTSIF_DRAGSELECT;
    to(x0, y0); button(1, 0); messages("down", 5); selected(o);
    to((x0 + x1) / 2, (y0 + y1) / 2); to(x1, y1); messages("moved", 5); cells("  held", 12, 3); selected(o);
    button(0, 0); messages("up", 5); cells("  released", 12, 3); selected(o);
    P_LONG("copy", general(o, DTM_COPY)); clip("copied");
}

int main(void)
{
    static UWORD pens[] = { ~0 };
    static struct TagItem st[] = { { SA_Width, 640 }, { SA_Height, 200 }, { SA_Depth, 4 }, { SA_DisplayID, 0x8000 }, { SA_Pens, (ULONG)pens }, { TAG_DONE } };
    static struct TagItem wt[] = { { WA_CustomScreen, 0 }, { WA_Top, 20 }, { WA_Width, 260 }, { WA_Height, 120 },
        { WA_IDCMP, IDCMP_IDCMPUPDATE | IDCMP_GADGETUP | IDCMP_GADGETDOWN | IDCMP_MOUSEBUTTONS }, { WA_Flags, WFLG_ACTIVATE }, { TAG_DONE } };
    static struct TagItem t[] = { { GA_Left, 16 }, { GA_Top, 30 }, { GA_Width, 100 }, { GA_Height, 27 }, { GA_ID, 5 }, { GA_RelVerify, TRUE }, { GA_Immediate, TRUE }, { ICA_TARGET, ICTARGET_IDCMP }, { TAG_IGNORE, 0 }, { TAG_DONE } };
    static const char *colours[] = { "plain\n", "\033[32mab\033[0mcd\n", "\033[33;42mab\033[0mcd\n", "ab\nc\nd\n\033[37mbelow\n", "\033[7mab\033[0mcd\n", "\033[34mab\n" };
    struct MsgPort *port;
    Object *o;
    int i;

    if (!dt_open()) return 0;
    if (!(scr = OpenScreenTagList(NULL, st))) return 0;
    wt[0].ti_Data = (ULONG)scr;
    if (!(w = OpenWindowTagList(NULL, wt))) return 0;
    port = CreateMsgPort();
    ireq = (struct IOStdReq *)CreateIORequest(port, sizeof(*ireq));
    if (!ireq || OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)ireq, 0)) return 0;

    P_SECTION("bit planes");
    for (i = 0; i < 6; i++)
    {
        wr("RAM:a", colours[i], -1);
        SetAPen(w->RPort, 15); RectFill(w->RPort, 6, 22, 250, 112);
        if (!(o = NewDTObjectA((APTR)"RAM:a", t))) continue;
        AddDTObject(w, NULL, o, 0); Delay(20); messages("added", 20);
        RefreshDTObjectA(o, w, NULL, NULL); Delay(5);
        quoted((UBYTE *)colours[i], 8); cells("", 6, 3);
        RemoveDTObject(w, o); DisposeDTObject(o);
    }

    SetAPen(w->RPort, 0); RectFill(w->RPort, 6, 22, 250, 112);
    wr("RAM:a", "First line of it\nsecond \033[1mbold\033[0m ok\nthird, or\n\tfourth\nfifth, a long line\nsixth\nseventh\n", -1);
    if (!(o = NewDTObjectA((APTR)"RAM:a", t))) return 0;
    AddDTObject(w, NULL, o, 0); messages("added", 40);
    RefreshDTObjectA(o, w, NULL, NULL); cells("drawn", 12, 3);
    marking = 0;
    drag(o, "without DTSIF_DRAGSELECT", 33, 33, 50, 50);
    marking = 1;
    drag(o, "in one line", 33, 33, 58, 34);
    drag(o, "over three lines", 33, 33, 50, 50);
    drag(o, "upwards", 50, 50, 33, 33);
    drag(o, "backwards in a line", 58, 41, 30, 41);
    drag(o, "behind the end of a line", 30, 50, 110, 50);
    drag(o, "a click", 33, 42, 33, 42);
    drag(o, "from a space", 58, 33, 90, 33);
    drag(o, "from behind the end", 105, 50, 33, 50);
    drag(o, "to a tab", 33, 50, 50, 56);
    drag(o, "before the text", 20, 41, 33, 41);
    drag(o, "over a change of style", 33, 41, 110, 41);
    Delay(60);
    general(o, DTM_CLEARSELECTED); RefreshDTObjectA(o, w, NULL, NULL);
    P_SECTION("double click");
    to(40, 42); button(1, 0); button(0, 0); button(1, 0); messages("down", 5); selected(o); button(0, 0); messages("up", 5); cells("  released", 12, 3); selected(o);
    P_LONG("copy", general(o, DTM_COPY)); clip("copied");
    Delay(60);
    {
        static const WORD at[][2] = { { 58, 34 }, { 40, 50 }, { 60, 50 }, { 100, 50 }, { 75, 42 }, { 110, 42 }, { 18, 34 } };
        for (i = 0; i < 7; i++)
        {
            Delay(60); probe_dec(at[i][0]); probe_ch(','); probe_dec(at[i][1]);
            to(at[i][0], at[i][1]); button(1, 0); button(0, 0); button(1, 0); button(0, 0); messages(" twice", 5); 
        }
    }
    Delay(60);
    P_SECTION("double click on a word");
    to(66, 34); button(1, 0); button(0, 0); button(1, 0); button(0, 0); messages("up", 5); selected(o); cells("  released", 12, 3);
    Delay(60);
    P_SECTION("scrolled");
    drag(o, "select", 33, 41, 50, 50);
    P_LONG("clear", general(o, DTM_CLEARSELECTED)); messages("after", 10); selected(o);
    P_LONG("TopVert 1", set1(o, DTA_TopVert, 1, TAG_IGNORE, 0));
    drag(o, "scrolled down", 33, 33, 50, 42);
    general(o, DTM_CLEARSELECTED);
    set1(o, DTA_TopHoriz, 0, DTA_TopVert, 0);
    P_SECTION("past the lower edge");
    Delay(50);
    to(33, 41); button(1, 0); to(33, 62); Delay(30); button(0, 0); Delay(5); { struct Message *m; while ((m = GetMsg(w->UserPort))) ReplyMsg(m); }
    { ULONG v = 0; get1(o, DTA_TopVert, &v); P_BOOL("scrolled by itself", v > 0); }
    RemoveDTObject(w, o); DisposeDTObject(o);

    P_SECTION("characters a word consists of");
    {
        static char all[100];
        int n = 0;
        for (i = 32; i < 127; i++) { all[n++] = i; if (n % 32 == 31) all[n++] = '\n'; }
        all[n++] = '\n';
        wr("RAM:c", all, n);
        t[0].ti_Data = 4; t[2].ti_Data = 250; t[3].ti_Data = 40;
        if ((o = NewDTObjectA((APTR)"RAM:c", t)))
        {
            AddDTObject(w, NULL, o, 0); messages("added", 40); RefreshDTObjectA(o, w, NULL, NULL);
            pause = 1;
            for (i = 32; i < 127; i++)
            {
                struct IntuiMessage *m; ULONG c = 0;
                to(8 + 8 * ((i - 32) % 31), 34 + 8 * ((i - 32) / 31)); button(1, 0); button(0, 0);
                while ((m = (struct IntuiMessage *)GetMsg(w->UserPort))) { c |= m->Class; ReplyMsg((struct Message *)m); }
                if (c & IDCMP_GADGETUP) probe_ch(i); else { if (i == 32) probe_s("space"); probe_ch(c & IDCMP_MOUSEBUTTONS ? ' ' : '?'); }
            }
            probe_ch('\n');
            RemoveDTObject(w, o); DisposeDTObject(o);
        }
    }
    CloseDevice((struct IORequest *)ireq); DeleteIORequest((struct IORequest *)ireq); DeleteMsgPort(port);
    CloseWindow(w); CloseScreen(scr); dt_close();
    return 0;
}
