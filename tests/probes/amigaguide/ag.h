/* shared by the amigaguide.library probes (Phase 254) */
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/ports.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <intuition/screens.h>
#include <libraries/amigaguide.h>
#include <utility/hooks.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/amigaguide_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/intuition.h>
#include <inline/amigaguide.h>
#include "probe.h"

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;
struct IntuitionBase *IntuitionBase = NULL;
struct Library *AmigaGuideBase = NULL;

static const char guide[] =
"@database t.guide\n@help h\n@index i\n@node Main \"The main page\"\nmain @{\"two\" link two} row\nrow 2\n@endnode\n"
"@node two \"Second\"\ntwo\n@endnode\n@node long \"Long\"\n0\n1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23\n24\n25\n26\n27\n28\n29\n30\n31\n32\n33\n34\n35\n36\n37\n38\n39\n@endnode\n"
"@node h \"Help\"\nhelp\n@endnode\n@node i \"Index\"\nindex\n@endnode\n";

static void wr(const char *name, const char *s)
{
    BPTR f = Open((STRPTR)name, MODE_NEWFILE); LONG n = 0;
    while (s[n]) n++;
    if (f) { Write(f, (APTR)s, n); Close(f); }
}

static void begin(void)
{
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 39);
    AmigaGuideBase = OpenLibrary((STRPTR)"amigaguide.library", 34);
    AssignLock((STRPTR)"HELP", Lock((STRPTR)"RAM:", ACCESS_READ));
    wr("RAM:t.guide", guide);
}

/* the windows but for the shell's and the Workbench's */
static int windows(const char *what)
{
    struct Screen *s; struct Window *w; int n = 0;

    probe_s(what); probe_s(" windows:\n");
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen)
        for (w = s->FirstWindow; w; w = w->NextWindow)
        {
            struct Gadget *g; struct Menu *m; struct MenuItem *i, *u;
            if (!w->Title || (w->Title[0] == 'A' && w->Title[5] == 'D') || (w->Title[0] == 'W' && w->Title[1] == 'o')) continue;
            n++;
            probe_s("  \""); probe_s((char *)w->Title); probe_s("\" "); probe_dec(w->LeftEdge); probe_ch(','); probe_dec(w->TopEdge); probe_ch(' ');
            probe_dec(w->Width); probe_ch('x'); probe_dec(w->Height); probe_s(" flags "); probe_hex(w->Flags & ~(WFLG_WINDOWACTIVE | 0xff000000UL | WFLG_REPORTMOUSE), 8);
            probe_s(" idcmp "); probe_hex(w->IDCMPFlags, 8);
            probe_s(" min "); probe_dec(w->MinWidth); probe_ch('x'); probe_dec(w->MinHeight); probe_s(" max "); probe_dec((UWORD)w->MaxWidth); probe_ch('x'); probe_dec((UWORD)w->MaxHeight);
            probe_s(w == IntuitionBase->ActiveWindow ? " active" : ""); probe_ch('\n');
            for (g = w->FirstGadget; g; g = g->NextGadget) if (!(g->GadgetType & GTYP_SYSTYPEMASK))
            {
                probe_s("    gadget "); probe_dec(g->GadgetID); probe_ch(' '); probe_dec(g->LeftEdge); probe_ch(','); probe_dec(g->TopEdge); probe_ch(' ');
                probe_dec(g->Width); probe_ch('x'); probe_dec(g->Height); probe_s(" flags "); probe_hex(g->Flags, 4); probe_s(" act "); probe_hex(g->Activation, 4); probe_ch('\n');
            }
            for (m = w->MenuStrip; m; m = m->NextMenu)
            {
                probe_s("    menu "); probe_s((char *)m->MenuName); probe_ch(':');
                for (i = m->FirstItem; i; i = i->NextItem)
                {
                    probe_ch(' ');
                    if (i->Flags & ITEMTEXT) probe_s((char *)((struct IntuiText *)i->ItemFill)->IText); else probe_ch('-');
                    if (i->Flags & COMMSEQ) { probe_ch('/'); probe_ch(i->Command); }
                    if (!(i->Flags & ITEMENABLED)) probe_s("(off)");
                    for (u = i->SubItem; u; u = u->NextItem) { probe_ch('>'); if (u->Flags & ITEMTEXT) probe_s((char *)((struct IntuiText *)u->ItemFill)->IText); }
                    probe_ch(',');
                }
                probe_ch('\n');
            }
        }
    return n;
}

static const char *kind(ULONG t)
{
    static const char *n[] = { "0", "Startup", "Login", "Logout", "Shutdown", "Activate", "Deactivate", "Active", "Inactive", "Status", "Cmd", "CmdReply", "ShutdownTool" };
    return t >= APSH_TOOL_ID && t <= APSH_TOOL_ID + 12 ? n[t - APSH_TOOL_ID] : "?";
}

/* the messages of the next ticks */
static int msgs(APTR h, const char *what, int ticks)
{
    struct AmigaGuideMsg *m; int i, n = 0;

    probe_s(what); probe_s(":\n");
    for (i = 0; i < ticks; i++)
    {
        while ((m = GetAmigaGuideMsg(h)))
        {
            n++;
            probe_s("  message "); probe_s(kind(m->agm_Type)); probe_s(" data ");
            if (m->agm_Data && m->agm_DSize && m->agm_DSize < 200 && (m->agm_Type == ToolCmdReplyID || m->agm_Type == ToolCmdID)) { probe_ch('"'); probe_s((char *)m->agm_Data); probe_ch('"'); }
            else probe_s(m->agm_Data ? "set" : "NULL");
            probe_s(" size "); probe_dec(m->agm_DSize); probe_s(" type "); probe_dec(m->agm_DType);
            probe_s(" returns "); probe_dec(m->agm_Pri_Ret); probe_ch(' '); probe_dec(m->agm_Sec_Ret);
            if (m->agm_Pri_Ret) { STRPTR s = GetAmigaGuideString(m->agm_Sec_Ret); probe_ch(' '); probe_s(s ? (char *)s : "NULL"); }
            probe_ch('\n');
            ReplyAmigaGuideMsg(m);
        }
        Delay(1);
    }
    return n;
}

static void title(void)
{
    struct Window *w;
    for (w = IntuitionBase->FirstScreen->FirstWindow; w; w = w->NextWindow)
        if (w->Title && !((w->Title[0] == 'A' && w->Title[5] == 'D') || (w->Title[0] == 'W' && w->Title[1] == 'o'))) { probe_s("  window \""); probe_s((char *)w->Title); probe_s("\"\n"); }
}

static void result(const char *what, ULONG r)
{
    probe_s(what); probe_s(" = "); probe_dec(r); probe_s(", IoErr "); probe_dec(IoErr()); probe_ch('\n');
}

/* ---- the guide window under the mouse and the keyboard ---- */
#ifdef AG_INPUT
#include <devices/input.h>
#include <devices/inputevent.h>
#include <intuition/gadgetclass.h>
#include <datatypes/datatypesclass.h>

static struct IOStdReq *ireq;
static int pause = 3;

static void input_open(void)
{
    ireq = (struct IOStdReq *)CreateIORequest(CreateMsgPort(), sizeof(struct IOStdReq));
    OpenDevice((STRPTR)"input.device", 0, (struct IORequest *)ireq, 0);
}
static void send(struct InputEvent *ie)
{
    ireq->io_Command = IND_WRITEEVENT; ireq->io_Data = (APTR)ie; ireq->io_Length = sizeof(*ie);
    DoIO((struct IORequest *)ireq); Delay(pause);
}
static void clear(struct InputEvent *ie) { UBYTE *b = (UBYTE *)ie; int i; for (i = 0; i < (int)sizeof *ie; i++) b[i] = 0; }
static struct Window *guide_window(void)
{
    struct Screen *s; struct Window *w;
    for (s = IntuitionBase->FirstScreen; s; s = s->NextScreen)
        for (w = s->FirstWindow; w; w = w->NextWindow)
            if (w->Title && !((w->Title[0] == 'A' && w->Title[5] == 'D') || (w->Title[0] == 'W' && w->Title[1] == 'o'))) return w;
    return NULL;
}
static struct Window *target;           /* NULL: the guide's window */
static void to(int x, int y)
{
    struct InputEvent ie; struct IEPointerPixel pp; struct Window *w = target ? target : guide_window();
    if (!w) return;
    clear(&ie);
    pp.iepp_Screen = w->WScreen; pp.iepp_Position.X = w->LeftEdge + x; pp.iepp_Position.Y = w->TopEdge + y;
    ie.ie_Class = IECLASS_NEWPOINTERPOS; ie.ie_SubClass = IESUBCLASS_PIXEL; ie.ie_Code = IECODE_NOBUTTON; ie.ie_EventAddress = (APTR)&pp;
    send(&ie);
}
static void button(int down)
{
    struct InputEvent ie;
    clear(&ie);
    ie.ie_Class = IECLASS_RAWMOUSE; ie.ie_Code = down ? IECODE_LBUTTON : IECODE_LBUTTON | IECODE_UP_PREFIX;
    ie.ie_Qualifier = IEQUALIFIER_RELATIVEMOUSE | (down ? IEQUALIFIER_LEFTBUTTON : 0);
    send(&ie);
}
static void key(int code, int qual)
{
    struct InputEvent ie;
    clear(&ie); ie.ie_Class = IECLASS_RAWKEY; ie.ie_Code = code; ie.ie_Qualifier = qual; send(&ie);
    clear(&ie); ie.ie_Class = IECLASS_RAWKEY; ie.ie_Code = code | IECODE_UP_PREFIX; ie.ie_Qualifier = qual; send(&ie);
}
/* title, place and what the guide's object shows */
static void state(const char *what)
{
    struct Window *w = guide_window(); struct Gadget *g;
    probe_s(what); probe_s(": ");
    if (!w) { probe_s("no window\n"); return; }
    probe_ch('"'); probe_s((char *)w->Title); probe_s("\" "); probe_dec(w->LeftEdge); probe_ch(','); probe_dec(w->TopEdge); probe_ch(' '); probe_dec(w->Width); probe_ch('x'); probe_dec(w->Height);
    for (g = w->FirstGadget; g; g = g->NextGadget)
        if ((g->GadgetType & (GTYP_SYSTYPEMASK | GTYP_GTYPEMASK)) == GTYP_CUSTOMGADGET && g->Width < 0 && g->Height < 0)
        {
            static const ULONG tg[] = { DTA_TopVert, DTA_VisibleVert, DTA_TotalVert, DTA_TopHoriz, DTA_VisibleHoriz, DTA_TotalHoriz }; int i;
            for (i = 0; i < 6; i++) { ULONG v = 0; GetAttr(tg[i], g, &v); probe_ch(' '); if (v < 100000) probe_dec(v); else probe_ch('0'); }
        }
    probe_ch('\n');
}
#endif
