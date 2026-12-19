/*
 * frontwin - Intuition's own drawing leaves the window's RastPort alone, and
 * a backdrop window never gets the clicks meant for the window in front of it
 * (InterChange: message text in the title bar; InterChange Plus: no input
 * after a click on the depth gadget).
 *
 * The program waits for two clicks inside the small window. Only V33 calls
 * are used; it passes on Kickstart 34.5 and 40.68.
 */
#include <exec/types.h>
#include <intuition/intuition.h>
#include <intuition/intuitionbase.h>
#include <graphics/rastport.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/graphics.h>
#include <inline/intuition.h>

extern struct ExecBase *SysBase;
extern struct DosLibrary *DOSBase;
struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase *GfxBase = NULL;

static int errors;

static void say(const char *s)
{
    LONG n = 0;

    while (s[n])
        n++;
    Write(Output(), (CONST APTR)s, n);
}

static void check(const char *what, int ok)
{
    say(ok ? "OK: " : "FAIL: ");
    say(what);
    say("\n");
    if (!ok)
        errors++;
}

static int kept(struct RastPort *rp)
{
    int ok = rp->cp_x == 50 && rp->cp_y == 40 && rp->FgPen == 3 && rp->BgPen == 2 && rp->DrawMode == JAM2;

    SetAPen(rp, 3);
    SetBPen(rp, 2);
    SetDrMd(rp, JAM2);
    Move(rp, 50, 40);
    return ok;
}

/* waits for a button press and returns the window that got it */
static struct Window *pressed(struct Window *a, struct Window *b)
{
    struct Window *got = NULL, *w;
    struct IntuiMessage *msg;
    int i;

    while (!got)
    {
        Wait((1L << a->UserPort->mp_SigBit) | (1L << b->UserPort->mp_SigBit));
        for (i = 0; i < 2; i++)
        {
            w = i ? b : a;
            while ((msg = (struct IntuiMessage *)GetMsg(w->UserPort)))
            {
                if (msg->Class == IDCMP_MOUSEBUTTONS && msg->Code == SELECTDOWN)
                    got = w;
                ReplyMsg((struct Message *)msg);
            }
        }
    }
    return got;
}

int main(void)
{
    static struct NewScreen ns = { 0, 0, 640, 200, 2, 0, 1, HIRES, CUSTOMSCREEN, NULL, NULL, NULL, NULL };
    static struct IntuiText text = { 1, 0, JAM1, 4, 2, NULL, (UBYTE *)"Gadget", NULL };
    static struct Gadget gad = { NULL, 120, 30, 60, 12, GFLG_GADGHCOMP, GACT_RELVERIFY, GTYP_BOOLGADGET, NULL, NULL, &text, 0, NULL, 1, NULL };
    static struct NewWindow small = { 200, 60, 200, 60, 0, 1, IDCMP_MOUSEBUTTONS, WFLG_DEPTHGADGET | WFLG_DRAGBAR | WFLG_ACTIVATE | WFLG_NOCAREREFRESH,
                                      &gad, NULL, (UBYTE *)"Small", NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
    static struct NewWindow back = { 0, 0, 640, 200, 0, 1, IDCMP_MOUSEBUTTONS, WFLG_BACKDROP | WFLG_BORDERLESS | WFLG_NOCAREREFRESH,
                                     NULL, NULL, NULL, NULL, NULL, 0, 0, 0, 0, CUSTOMSCREEN };
    struct Screen *s;
    struct Window *w, *b;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary((CONST_STRPTR)"intuition.library", 33);
    GfxBase = (struct GfxBase *)OpenLibrary((CONST_STRPTR)"graphics.library", 33);
    if (!IntuitionBase || !GfxBase)
        return 20;
    say("start\n");             /* may open the console window */
    if (!(s = OpenScreen(&ns)))
        return 20;
    small.Screen = back.Screen = s;
    w = OpenWindow(&small);
    b = OpenWindow(&back);      /* opened later, still behind */
    if (!w || !b)
        return 20;
    Delay(10);

    kept(w->RPort);
    SetWindowTitles(w, (UBYTE *)"Another title", (UBYTE *)-1);
    check("SetWindowTitles", kept(w->RPort));
    RefreshGadgets(&gad, w, NULL);
    check("RefreshGadgets", kept(w->RPort));
    RefreshWindowFrame(w);
    check("RefreshWindowFrame", kept(w->RPort));
    ActivateWindow(b);
    Delay(10);
    check("deactivation", kept(w->RPort));
    ActivateWindow(w);
    Delay(10);
    check("activation", kept(w->RPort));

    say("click 1\n");
    check("backdrop opened later", pressed(w, b) == w);
    WindowToBack(w);
    Delay(10);
    say("click 2\n");
    check("after WindowToBack", pressed(w, b) == w);

    CloseWindow(w);
    CloseWindow(b);
    CloseScreen(s);
    CloseLibrary((struct Library *)GfxBase);
    CloseLibrary((struct Library *)IntuitionBase);
    if (!errors)
        say("PASS: frontwin\n");
    return errors;
}
