/*
 * Shared by the asl file requester probes: a drawer with known contents,
 * the requester in a process of its own, keys and clicks through
 * input.device, and the list's text read back from the screen.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/io.h>
#include <devices/input.h>
#include <devices/inputevent.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <libraries/asl.h>
#include <string.h>
#include <clib/exec_protos.h>
#include <clib/alib_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/asl_protos.h>
#include "probe.h"

struct IntuitionBase *IntuitionBase;
struct Library *GfxBase;
struct Library *AslBase;

static struct TagItem tags[24];
static int ntags;
static struct FileRequester *fr;
static ULONG reqtype = ASL_FileRequest;
static volatile LONG answer = -1;       /* AslRequest()'s result, -1: still open */
static struct IOStdReq *in;
static UBYTE glyph[128][8];

static void tag(ULONG t, ULONG d)
{
    tags[ntags].ti_Tag = t;
    tags[ntags++].ti_Data = d;
    tags[ntags].ti_Tag = TAG_DONE;
}

static void str(const char *s) { probe_s(s ? s : "(null)"); }
static void num(LONG v) { probe_dec(v); probe_ch(' '); }

/* ---- the drawer --------------------------------------------------------- */

static void dated(const char *path, LONG day)
{
    struct DateStamp d;

    d.ds_Days = day;
    d.ds_Minute = 754;
    d.ds_Tick = 0;
    SetFileDate((STRPTR)path, &d);
}

static void file(const char *path, LONG size, LONG day)
{
    static char b[2048];
    BPTR f = Open((STRPTR)path, MODE_NEWFILE);

    if (!f)
        return;
    while (size > 0) {
        LONG k = size > 2048 ? 2048 : size;
        Write(f, b, k);
        size -= k;
    }
    Close(f);
    dated(path, day);
}

static void drawer(const char *path)
{
    BPTR l = CreateDir((STRPTR)path);
    if (l)
        UnLock(l);
}

static void setup(void)
{
    char n[20];
    int i;

    drawer("RAM:aslt");
    drawer("RAM:aslt/Drawer1");
    drawer("RAM:aslt/Drawer1/sub");
    drawer("RAM:aslt/zeta dir");
    drawer("RAM:aslt/empty");
    file("RAM:aslt/alpha", 5, 5400);
    file("RAM:aslt/Beta.txt", 1234, 5500);
    file("RAM:aslt/gamma.info", 70, 5600);
    file("RAM:aslt/Drawer1.info", 70, 5600);
    file("RAM:aslt/a_file_with_a_long_name_30char", 12345, 5700);
    file("RAM:aslt/.dot", 1, 5700);
    file("RAM:aslt/exec.c", 9999, 5800);
    file("RAM:aslt/zz", 0, 11000);
    file("RAM:aslt/Drawer1/inside", 3, 5000);
    dated("RAM:aslt/Drawer1/sub", 5000);
    dated("RAM:aslt/Drawer1", 5100);
    dated("RAM:aslt/zeta dir", 5200);
    dated("RAM:aslt/empty", 5300);
    drawer("RAM:aslm");
    for (i = 0; i < 30; i++) {
        strcpy(n, "RAM:aslm/file00");
        n[13] = '0' + i / 10;
        n[14] = '0' + i % 10;
        file(n, i * 10, 5000 + i);
    }
}

/* ---- keys and clicks ---------------------------------------------------- */

static void event(struct InputEvent *e)
{
    ULONG secs, mics;

    CurrentTime(&secs, &mics);
    e->ie_TimeStamp.tv_secs = secs;
    e->ie_TimeStamp.tv_micro = mics;
    in->io_Command = IND_WRITEEVENT;
    in->io_Data = e;
    in->io_Length = sizeof(*e);
    DoIO((struct IORequest *)in);
}

static void raw(UBYTE class, UWORD code, UWORD qual)
{
    static struct InputEvent e;

    memset(&e, 0, sizeof(e));
    e.ie_Class = class;
    e.ie_Code = code;
    e.ie_Qualifier = qual;
    event(&e);
}

static void key(UWORD code, UWORD qual)
{
    raw(IECLASS_RAWKEY, code, qual);
    raw(IECLASS_RAWKEY, code | IECODE_UP_PREFIX, qual);
    Delay(8);
}

static void click(WORD x, WORD y, UWORD qual, int times)
{
    static struct IEPointerPixel pp;
    static struct InputEvent e;

    pp.iepp_Screen = IntuitionBase->ActiveScreen;
    pp.iepp_Position.X = x;
    pp.iepp_Position.Y = y;
    memset(&e, 0, sizeof(e));
    e.ie_Class = IECLASS_NEWPOINTERPOS;
    e.ie_SubClass = IESUBCLASS_PIXEL;
    e.ie_EventAddress = &pp;
    event(&e);
    Delay(2);
    while (times-- > 0) {
        raw(IECLASS_RAWMOUSE, IECODE_LBUTTON, qual | IEQUALIFIER_RELATIVEMOUSE);
        Delay(3);
        raw(IECLASS_RAWMOUSE, IECODE_LBUTTON | IECODE_UP_PREFIX, qual | IEQUALIFIER_RELATIVEMOUSE);
        Delay(3);
    }
    Delay(8);
}

/* ---- the screen's text -------------------------------------------------- */

static void glyphs(void)
{
    static struct TextAttr ta = { (STRPTR)"topaz.font", 8, 0, 0 };
    struct TextFont *f = OpenFont(&ta);
    struct Window *w = OpenWindowTags(NULL, WA_Left, 600, WA_Top, 100, WA_Width, 30, WA_Height, 20,
                                      WA_Flags, WFLG_BORDERLESS, TAG_DONE);
    int c, x, y;
    char b;

    SetFont(w->RPort, f);
    SetAPen(w->RPort, 1);
    SetBPen(w->RPort, 0);
    SetDrMd(w->RPort, JAM2);
    for (c = 32; c < 127; c++) {
        b = c;
        Move(w->RPort, 0, 6);
        Text(w->RPort, &b, 1);
        for (y = 0; y < 8; y++)
            for (x = 0, glyph[c][y] = 0; x < 8; x++)
                if (ReadPixel(w->RPort, x, y) == 1)
                    glyph[c][y] |= 0x80 >> x;
    }
    CloseWindow(w);
}

/* a line of topaz 8 at x0,y0 into out (without trailing spaces), the pen of
 * its first pixel and the background's; returns its length */
static int readline(struct Window *w, int x0, int y0, int cols, char *out, int *pen, int *bg)
{
    int c, x, y, k, len = 0;

    *bg = ReadPixel(w->RPort, x0 - 1, y0);
    *pen = -1;
    for (k = 0; k < cols; k++) {
        UBYTE m[8];

        for (y = 0; y < 8; y++)
            for (x = 0, m[y] = 0; x < 8; x++) {
                int p = ReadPixel(w->RPort, x0 + k * 8 + x, y0 + y);

                if (p != *bg) {
                    m[y] |= 0x80 >> x;
                    if (*pen < 0)
                        *pen = p;
                }
            }
        out[k] = '?';
        for (c = 32; c < 127; c++) {
            for (y = 0; y < 8 && glyph[c][y] == m[y]; y++)
                ;
            if (y == 8) {
                out[k] = c;
                break;
            }
        }
        if (out[k] != ' ')
            len = k + 1;
    }
    out[len] = 0;
    return len;
}

/* ---- the requester ------------------------------------------------------ */

static void child(void)
{
    answer = AslRequest(fr, NULL) ? 1 : 0;
}

static struct Window *open_requester(void)
{
    struct Window *before = IntuitionBase->ActiveWindow, *w;
    int i;

    fr = AllocAslRequest(reqtype, tags);
    answer = -1;
    CreateNewProcTags(NP_Entry, (ULONG)child, NP_StackSize, 16384, NP_Name, (ULONG)"asl probe", TAG_DONE);
    for (i = 0; i < 150; i++) {
        Delay(2);
        w = IntuitionBase->ActiveWindow;
        if (w && w != before && w->Title && w->UserPort)
            break;
    }
    Delay(25);
    return IntuitionBase->ActiveWindow;
}

static void close_requester(void)
{
    int i;

    if (answer < 0)
        key(0x33, IEQUALIFIER_RCOMMAND);        /* Amiga-C */
    for (i = 0; i < 100 && answer < 0; i++)
        Delay(2);
    FreeAslRequest(fr);
    ntags = 0;
}

static BOOL init(void)
{
    struct MsgPort *port = CreatePort(NULL, 0);

    IntuitionBase = (struct IntuitionBase *)OpenLibrary("intuition.library", 37);
    GfxBase = OpenLibrary("graphics.library", 37);
    AslBase = OpenLibrary("asl.library", 38);
    in = (struct IOStdReq *)CreateExtIO(port, sizeof(struct IOStdReq));
    if (!IntuitionBase || !GfxBase || !AslBase || !in ||
        OpenDevice("input.device", 0, (struct IORequest *)in, 0))
        return FALSE;
    glyphs();
    return TRUE;
}
