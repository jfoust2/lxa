/*
 * Probe (Phase 254): what a buttongclass or frbuttonclass gadget tells its
 * target while it is held down, and how much of that waits at a window that
 * does not read its messages.
 * rdd: time 60
 */
#include <intuition/intuition.h>
#include <intuition/icclass.h>
#include <intuition/gadgetclass.h>
#include <intuition/imageclass.h>
#define AG_INPUT
#include "../amigaguide/ag.h"

static struct Window *win;

static void report(const char *what)
{
    struct IntuiMessage *m; int last = 0x7fffffff, n = 0;
    probe_s(what); probe_s(":");
    while ((m = (struct IntuiMessage *)GetMsg(win->UserPort)))
    {
        if (m->Class == IDCMP_IDCMPUPDATE)
        {
            struct TagItem *t = (struct TagItem *)m->IAddress;
            LONG id = GetTagData(GA_ID, 0, t);
            if (id != last) { if (n > 1) probe_s(" (repeated)"); probe_s(" update "); probe_dec(id); last = id; n = 0; if (t->ti_Tag != GA_ID || t[1].ti_Tag != TAG_DONE) probe_s(" and more"); }
            n++;
        }
        else if (m->Class == IDCMP_GADGETUP || m->Class == IDCMP_GADGETDOWN) { if (n > 1) probe_s(" (repeated)"); n = 0; last = 0x7fffffff; probe_s(m->Class == IDCMP_GADGETUP ? " up" : " down"); }
        ReplyMsg((struct Message *)m);
    }
    if (n > 1) probe_s(" (repeated)");
    probe_ch('\n');
}

static void one(const char *class, ULONG toggle)
{
    Object *im = NewObject(NULL, (STRPTR)"frameiclass", IA_Width, 40, IA_Height, 20, TAG_DONE), *g;

    g = NewObject(NULL, (STRPTR)class, GA_Left, 50, GA_Top, 40, GA_Image, im, GA_ID, 7, GA_Immediate, TRUE, GA_RelVerify, TRUE, GA_ToggleSelect, toggle, ICA_TARGET, ICTARGET_IDCMP, TAG_DONE);
    probe_s("== "); probe_s(class); probe_s(toggle ? " toggle\n" : "\n");
    if (!g) { probe_s("no object\n"); return; }
    AddGadget(win, (struct Gadget *)g, -1); RefreshGList((struct Gadget *)g, win, NULL, 1); Delay(5); report("added");
    to(60, 50); Delay(5); report("over it");
    button(1); Delay(14); report("pressed"); Delay(60); report("held");
    to(150, 90); Delay(14); report("outside"); Delay(50); report("held outside");
    to(62, 52); Delay(14); report("back"); Delay(50); report("held again");
    button(0); Delay(10); report("released");
    button(1); Delay(14); report("down again"); to(150, 90); Delay(14); report("out"); button(0); Delay(10); report("released outside");
    RemoveGadget(win, (struct Gadget *)g); DisposeObject(g); DisposeObject(im);
}

static void drag(int what)
{
    Object *g = NewObject(NULL, (STRPTR)"propgclass", GA_Left, 50, GA_Top, 30, GA_Width, 12, GA_Height, 80, GA_ID, 9, GA_Immediate, TRUE, GA_RelVerify, TRUE, GA_FollowMouse, TRUE, PGA_Total, 100, PGA_Visible, 10, PGA_Freedom, FREEVERT, ICA_TARGET, ICTARGET_IDCMP, TAG_DONE);
    struct IntuiMessage *m; int i, n = 0, last = -1;

    if (!g) return;
    AddGadget(win, (struct Gadget *)g, -1); RefreshGList((struct Gadget *)g, win, NULL, 1); Delay(5);
    to(56, 34); button(1); for (i = 1; i < 12; i++) to(56, 34 + 4 * i); if (what) button(0); Delay(10);
    while ((m = (struct IntuiMessage *)GetMsg(win->UserPort))) { if (m->Class == IDCMP_IDCMPUPDATE) { n++; last = GetTagData(PGA_Top, -1, (struct TagItem *)m->IAddress); } ReplyMsg((struct Message *)m); }
    probe_s(what ? "drag and release: " : "drag: "); probe_dec(n); probe_s(" updates, last top "); probe_dec(last); probe_ch('\n');
    if (!what) button(0);
    Delay(10); while ((m = (struct IntuiMessage *)GetMsg(win->UserPort))) ReplyMsg((struct Message *)m);
    RemoveGadget(win, (struct Gadget *)g); DisposeObject(g);
}

int main(void)
{
    begin(); input_open();
    win = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 300, WA_Height, 120, WA_Activate, TRUE, WA_IDCMP, IDCMP_IDCMPUPDATE | IDCMP_GADGETUP | IDCMP_GADGETDOWN, TAG_DONE);
    if (!win) return 1;
    target = win; Delay(10);
    one("buttongclass", FALSE); one("buttongclass", TRUE); one("frbuttonclass", FALSE);
    drag(0); drag(1);
    CloseWindow(win);
    target = win = OpenWindowTags(NULL, WA_Left, 20, WA_Top, 20, WA_Width, 300, WA_Height, 120, WA_Activate, TRUE, WA_RptQueue, 6, WA_IDCMP, IDCMP_IDCMPUPDATE, TAG_DONE);
    if (!win) return 1;
    Delay(10); probe_s("WA_RptQueue 6, "); drag(0);
    CloseWindow(win);
    return 0;
}
