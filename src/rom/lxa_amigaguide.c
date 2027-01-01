/*
 * lxa - amigaguide.library: on-line help for programs.
 *
 * Part of lxa. Licensed under the MIT License.
 *
 * The pages come from amigaguide.datatype; the library puts such an object
 * into a window with scrollers, menus and keys.  OpenAmigaGuideA() does
 * this on the caller's own process and returns when the window is closed;
 * OpenAmigaGuideAsyncA() starts a process that waits for the program's
 * commands and opens the window when one asks for a page.
 * Behaviour: probes amigaguide/ (async, window, options, host, xref, menus,
 * rexx) and the published autodocs.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <exec/initializers.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <intuition/intuition.h>
#include <intuition/gadgetclass.h>
#include <intuition/imageclass.h>
#include <intuition/icclass.h>
#include <graphics/displayinfo.h>
#include <libraries/gadtools.h>
#include <libraries/asl.h>
#include <datatypes/datatypes.h>
#include <datatypes/datatypesclass.h>
#include <rexx/storage.h>
#include <utility/tagitem.h>
#include <utility/hooks.h>

#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/utility_protos.h>
#include <clib/gadtools_protos.h>
#include <clib/asl_protos.h>
#include <clib/datatypes_protos.h>
#include <clib/rexxsyslib_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/intuition.h>
#include <inline/graphics.h>
#include <inline/utility.h>
#include <inline/gadtools.h>
#include <inline/asl.h>
#include <inline/datatypes.h>
#include <inline/rexxsyslib.h>

#include "datatypes/guidepriv.h"
#include "util.h"

#define VERSION    40
#define REVISION   4
#define EXLIBNAME  "amigaguide"
#define EXLIBVER   " 40.4 (10.6.93)\r\n"

char __aligned _g_amigaguide_ExLibName [] = EXLIBNAME ".library";
char __aligned _g_amigaguide_ExLibID   [] = EXLIBNAME EXLIBVER;
char __aligned _g_amigaguide_Copyright [] = "(C)opyright 2027 by the lxa authors. Licensed under the MIT License.";

char __aligned _g_amigaguide_VERSTRING [] = "\0$VER: " EXLIBNAME EXLIBVER;

struct ExecBase      *SysBase = NULL;

struct DosLibrary    *DOSBase = NULL;
struct IntuitionBase *IntuitionBase = NULL;
struct GfxBase       *GfxBase = NULL;
struct Library       *UtilityBase = NULL;
struct Library       *GadToolsBase = NULL;
struct Library       *DataTypesBase = NULL;
struct Library       *AslBase = NULL;
struct Library       *RexxSysBase = NULL;

static struct GuideShared shared;
static struct List        loaded;       /* names of the cross reference files */

#define NAMELEN 256

/* the arrows have these IDs, scrollers and page have none */
enum { GID_LEFT = 100, GID_UP, GID_RIGHT, GID_DOWN };

/* what the scrollers report (ICA_MAP) */
#define SCROLL_VERT  (TAG_USER + 0x4c580010)
#define SCROLL_HORIZ (TAG_USER + 0x4c580011)

/* a command from the program */
struct GuideCmd
{
    struct Message msg;                 /* mn_ReplyPort: CloseAmigaGuide() waits */
    LONG           len;
    UBYTE          text[1];
};

struct GuideHandle
{
    struct MsgPort *client;             /* messages to the program */
    struct MsgPort *port;               /* commands from it; NULL: nobody listens */
    struct MsgPort *rexx;
    struct Task    *parent;             /* waits for the process to start */
    BOOL            async, noactivate, failed;
    LONG            error;
    ULONG           group;
    struct Screen  *screen;             /* the program's own */
    BPTR            lock;
    STRPTR         *context;
    LONG            context_id;
    LONG            line;

    Object         *o;
    struct Window  *w;
    struct Screen  *pub;
    struct DrawInfo *dri;
    APTR            vi;
    struct Menu    *menu;
    Object         *images[4];
    struct Gadget  *gads[6];            /* the arrows, horizontal and vertical scroller */
    BOOL            quit;

    UBYTE           file[NAMELEN], node[64], pubname[64];
    UBYTE           portname[64], rexxname[72];
    UBYTE           title[NAMELEN];
};

/* ---- small things -------------------------------------------------------- */

static LONG length(CONST_STRPTR s)
{
    LONG n = 0;
    while (s && s[n])
        n++;
    return n;
}

static void copy(UBYTE *to, CONST_STRPTR s, LONG max)
{
    LONG i;
    for (i = 0; s && s[i] && i < max - 1; i++)
        to[i] = s[i];
    to[i] = 0;
}

static void append(UBYTE *to, CONST_STRPTR s, LONG max)
{
    LONG n = length(to);
    copy(to + n, s, max - n);
}

static void append_number(UBYTE *to, LONG v, LONG max)
{
    UBYTE d[12];
    LONG i = 11;
    BOOL neg = v < 0;
    d[i] = 0;
    if (neg)
        v = -v;
    do
        d[--i] = '0' + v % 10;
    while (v /= 10);
    if (neg)
        d[--i] = '-';
    append(to, d + i, max);
}

static void set(struct TagItem *t, ULONG name, ULONG data)
{
    t->ti_Tag  = name;
    t->ti_Data = data;
}

static ULONG get(Object *o, ULONG what)
{
    ULONG v = 0;
    GetAttr(what, o, &v);
    return v;
}

static BOOL need(struct Library **base, const char *name, LONG version)
{
    if (!*base)
        *base = OpenLibrary((STRPTR)name, version);
    return *base != NULL;
}

/* ---- ARexx programs ------------------------------------------------------ */

struct Script
{
    BOOL  string;
    UBYTE port[72];
    UBYTE command[1];
};

/* a process of its own sends the program to RexxMast and waits for its end */
static void script_process(void)
{
    struct Script *s;
    struct MsgPort *reply, *rexx;
    struct RexxMsg *m;

    Forbid();
    s = FindTask(NULL)->tc_UserData;
    Permit();
    if (need(&RexxSysBase, "rexxsyslib.library", 36) && (reply = CreateMsgPort()))
    {
        if ((m = CreateRexxMsg(reply, NULL, s->port[0] ? s->port : NULL)))
        {
            m->rm_Action = RXCOMM | (s->string ? RXFF_STRING : 0);
            if ((m->rm_Args[0] = (STRPTR)CreateArgstring(s->command, length(s->command))))
            {
                Forbid();
                if ((rexx = FindPort((STRPTR)"REXX")))
                    PutMsg(rexx, &m->rm_Node);
                Permit();
                if (rexx)
                {
                    WaitPort(reply);
                    GetMsg(reply);
                }
                DeleteArgstring(m->rm_Args[0]);
            }
            DeleteRexxMsg(m);
        }
        DeleteMsgPort(reply);
    }
    FreeVec(s);
}

static void run_rexx(const UBYTE *command, BOOL string, const UBYTE *port)
{
    LONG n = length(command) + 1;
    struct Script *s = AllocVec(sizeof(*s) + n, MEMF_PUBLIC | MEMF_CLEAR);
    struct TagItem t[5];
    struct Process *p;

    if (!s)
        return;
    s->string = string;
    copy(s->port, port, sizeof(s->port));
    copy(s->command, command, n);
    set(&t[0], NP_Entry, (ULONG)script_process);
    set(&t[1], NP_Name, (ULONG)"AmigaGuide ARexx");
    set(&t[2], NP_StackSize, 8192);
    set(&t[3], TAG_DONE, 0);
    Forbid();
    if ((p = CreateNewProc(t)))
        p->pr_Task.tc_UserData = s;
    Permit();
    if (!p)
        FreeVec(s);
}

/* ---- library ------------------------------------------------------------- */

struct Library * __g_lxa_amigaguide_InitLib ( register struct Library   *libbase __asm("d0"),
                                              register BPTR              seglist __asm("a0"),
                                              register struct ExecBase  *sysb __asm("a6"))
{
    SysBase = sysb;
    InitSemaphore(&shared.lock);
    NewList(&shared.xrefs);
    NewList(&shared.hosts);
    NewList(&loaded);
    shared.rexx = run_rexx;
    if (!need((struct Library **)&DOSBase, "dos.library", 39) || !need((struct Library **)&IntuitionBase, "intuition.library", 39) ||
        !need((struct Library **)&GfxBase, "graphics.library", 39) || !need(&UtilityBase, "utility.library", 39))
        return NULL;
    return libbase;
}

BPTR __g_lxa_amigaguide_ExpungeLib ( register struct Library *libbase __asm("a6") )
{
    return 0;
}

struct Library * __g_lxa_amigaguide_OpenLib ( register struct Library *libbase __asm("a6") )
{
    libbase->lib_OpenCnt++;
    libbase->lib_Flags &= ~LIBF_DELEXP;
    return libbase;
}

BPTR __g_lxa_amigaguide_CloseLib ( register struct Library *libbase __asm("a6") )
{
    libbase->lib_OpenCnt--;
    return 0;
}

ULONG __g_lxa_amigaguide_ExtFuncLib ( void )
{
    return 0;
}

ULONG _amigaguide_Reserved ( void )
{
    DPRINTF (LOG_DEBUG, "_amigaguide: private function called\n");
    return 0;
}

/* ---- messages to the program --------------------------------------------- */

static void tell(struct GuideHandle *h, ULONG type, LONG primary, LONG secondary, struct GuideCmd *cmd)
{
    LONG size = sizeof(struct AmigaGuideMsg) + (cmd ? cmd->len + 1 : 0);
    struct AmigaGuideMsg *m;

    if (!h->client || !(m = AllocVec(size, MEMF_PUBLIC | MEMF_CLEAR)))
        return;
    m->agm_Msg.mn_Length = size;
    m->agm_Type    = type;
    m->agm_Pri_Ret = primary;
    m->agm_Sec_Ret = secondary;
    if (cmd)
    {
        copy((UBYTE *)(m + 1), cmd->text, cmd->len + 1);
        m->agm_Data  = m + 1;
        m->agm_DSize = size;
    }
    PutMsg(h->client, &m->agm_Msg);
}

/* ---- the window ---------------------------------------------------------- */

static struct NewMenu menus[] =
{
    { NM_TITLE, (STRPTR)"Project",        NULL, 0, 0, NULL },
    { NM_ITEM,  (STRPTR)"Open...",        (STRPTR)"O", 0, 0, (APTR)'O' },
    { NM_ITEM,  NM_BARLABEL,              NULL, 0, 0, NULL },
    { NM_ITEM,  (STRPTR)"Save As...",     (STRPTR)"A", 0, 0, (APTR)'A' },
    { NM_ITEM,  NM_BARLABEL,              NULL, 0, 0, NULL },
    { NM_ITEM,  (STRPTR)"Print",          (STRPTR)"P", 0, 0, (APTR)'P' },
    { NM_ITEM,  (STRPTR)"About...",       (STRPTR)"?", 0, 0, (APTR)'?' },
    { NM_ITEM,  NM_BARLABEL,              NULL, 0, 0, NULL },
    { NM_ITEM,  (STRPTR)"Quit",           (STRPTR)"Q", 0, 0, (APTR)'Q' },
    { NM_TITLE, (STRPTR)"Edit",           NULL, 0, 0, NULL },
    { NM_ITEM,  (STRPTR)"Mark",           (STRPTR)"B", NM_ITEMDISABLED, 0, (APTR)'B' },
    { NM_ITEM,  (STRPTR)"Copy",           (STRPTR)"C", 0, 0, (APTR)'C' },
    { NM_ITEM,  NM_BARLABEL,              NULL, 0, 0, NULL },
    { NM_ITEM,  (STRPTR)"Select All",     (STRPTR)"[", NM_ITEMDISABLED, 0, (APTR)'[' },
    { NM_ITEM,  (STRPTR)"Clear Selected", (STRPTR)"]", 0, 0, (APTR)']' },
    { NM_TITLE, (STRPTR)"Window",         NULL, 0, 0, NULL },
    { NM_ITEM,  (STRPTR)"Minimize",       NULL, 0, 0, (APTR)1 },
    { NM_ITEM,  (STRPTR)"Normal",         NULL, 0, 0, (APTR)2 },
    { NM_ITEM,  (STRPTR)"Maximize",       NULL, 0, 0, (APTR)3 },
    { NM_TITLE, (STRPTR)"Prefs",          NULL, 0, 0, NULL },
    { NM_ITEM,  (STRPTR)"Save As Defaults", (STRPTR)"D", 0, 0, (APTR)'D' },
    { NM_END,   NULL,                     NULL, 0, 0, NULL }
};

/* the file "Save As Defaults" writes: where the window was, without its
 * borders, and what its zoom gadget leads to */
struct Snapshot
{
    WORD         width, height;         /* of the screen */
    struct IBox  inner;
    struct IBox  selection;
    struct IBox  zoom;
};

/* what the window has around the page */
static LONG frame_width(struct Window *w)
{
    return w->BorderLeft + w->BorderRight + 4;
}

static LONG frame_height(struct Window *w)
{
    return w->BorderTop + w->BorderBottom + 2;
}

static BPTR open_snapshot(struct GuideHandle *h, const char *dir, LONG mode)
{
    UBYTE path[NAMELEN], name[64];
    struct List *l;
    struct PubScreenNode *n;
    BPTR lock;

    copy(name, NULL, sizeof(name));
    l = LockPubScreenList();
    for (n = (struct PubScreenNode *)l->lh_Head; n->psn_Node.ln_Succ; n = (struct PubScreenNode *)n->psn_Node.ln_Succ)
        if (n->psn_Screen == h->w->WScreen)
            copy(name, (STRPTR)n->psn_Node.ln_Name, sizeof(name));
    UnlockPubScreenList();
    if (!name[0])
        return 0;
    copy(path, (STRPTR)dir, NAMELEN);
    append(path, (STRPTR)"AmigaGuide", NAMELEN);
    if (mode == MODE_NEWFILE && (lock = CreateDir(path)))
        UnLock(lock);
    AddPart(path, name, NAMELEN);
    return Open(path, mode);
}

static void save_snapshot(struct GuideHandle *h)
{
    static const char * const dirs[] = { "ENV:", "ENVARC:" };
    struct Window *w = h->w;
    struct Snapshot s;
    LONG i;
    BPTR fh;

    s.width  = w->WScreen->Width;
    s.height = w->WScreen->Height;
    s.inner.Left   = w->LeftEdge;
    s.inner.Top    = w->TopEdge;
    s.inner.Width  = w->Width - frame_width(w);
    s.inner.Height = w->Height - frame_height(w);
    s.selection.Left = s.selection.Top = s.selection.Width = s.selection.Height = 0;
    s.zoom.Left   = 0;
    s.zoom.Top    = w->WScreen->BarHeight + 1;
    s.zoom.Width  = w->WScreen->Width / 2;
    s.zoom.Height = w->WScreen->Height - 34;
    for (i = 0; i < 2; i++)
        if ((fh = open_snapshot(h, dirs[i], MODE_NEWFILE)))
        {
            Write(fh, &s, sizeof(s));
            Close(fh);
        }
}

static struct Gadget *new_scroller(struct GuideHandle *h, struct Gadget *prev, BOOL vert, LONG dy, LONG dh, struct Image **im)
{
    static struct TagItem map_v[] = { { PGA_Top, SCROLL_VERT }, { TAG_DONE } }, map_h[] = { { PGA_Top, SCROLL_HORIZ }, { TAG_DONE } };
    struct TagItem t[20];
    LONG i = 0;

    set(&t[i++], GA_Previous, (ULONG)prev);
    set(&t[i++], ICA_MAP, (ULONG)(vert ? map_v : map_h));
    if (vert)
    {
        set(&t[i++], GA_RelRight, 5 - im[1]->Width);
        set(&t[i++], GA_Top, dy);
        set(&t[i++], GA_Width, im[1]->Width - 8);
        set(&t[i++], GA_RelHeight, dh);
        set(&t[i++], GA_RightBorder, TRUE);
    }
    else
    {
        set(&t[i++], GA_Left, 3);
        set(&t[i++], GA_RelBottom, dy);
        set(&t[i++], GA_RelWidth, -(im[1]->Width + 2 * im[0]->Width + 4));
        set(&t[i++], GA_Height, dh);
        set(&t[i++], GA_BottomBorder, TRUE);
    }
    set(&t[i++], GA_Immediate, TRUE);
    set(&t[i++], GA_RelVerify, TRUE);
    set(&t[i++], GA_FollowMouse, TRUE);
    set(&t[i++], PGA_Freedom, vert ? FREEVERT : FREEHORIZ);
    set(&t[i++], PGA_NewLook, TRUE);
    set(&t[i++], PGA_Borderless, TRUE);
    set(&t[i++], ICA_TARGET, ICTARGET_IDCMP);
    set(&t[i++], TAG_DONE, 0);
    return NewObjectA(NULL, (STRPTR)"propgclass", t);
}

static void free_gadgets(struct GuideHandle *h)
{
    LONG i;
    for (i = 0; i < 6; i++)
    {
        if (h->gads[i])
            DisposeObject(h->gads[i]);
        h->gads[i] = NULL;
    }
    for (i = 0; i < 4; i++)
    {
        if (h->images[i])
            DisposeObject(h->images[i]);
        h->images[i] = NULL;
    }
}

static BOOL make_gadgets(struct GuideHandle *h, struct Screen *s)
{
    static const ULONG which[4] = { LEFTIMAGE, UPIMAGE, RIGHTIMAGE, DOWNIMAGE };
    struct Gadget *prev = NULL;
    struct TagItem t[12];
    struct Image *im[4];
    LONG i, size_h, right, top;

    for (i = 0; i < 4; i++)
    {
        set(&t[0], SYSIA_DrawInfo, (ULONG)h->dri);
        set(&t[1], SYSIA_Which, which[i]);
        set(&t[2], SYSIA_Size, s->Flags & SCREENHIRES ? SYSISIZE_MEDRES : SYSISIZE_LOWRES);
        set(&t[3], TAG_DONE, 0);
        if (!(h->images[i] = NewObjectA(NULL, (STRPTR)"sysiclass", t)))
            return FALSE;
        im[i] = (struct Image *)h->images[i];
    }
    size_h = im[0]->Height;
    right  = im[1]->Width;
    top    = s->WBorTop + s->Font->ta_YSize + 1;
    for (i = 0; i < 4; i++)
    {
        LONG n = 0;
        set(&t[n++], GA_Previous, (ULONG)prev);
        set(&t[n++], GA_ID, GID_LEFT + i);
        set(&t[n++], GA_Image, (ULONG)im[i]);
        set(&t[n++], GA_RelRight, i & 1 ? 1 - right : 1 - right - (i == 0 ? 2 : 1) * im[0]->Width);
        set(&t[n++], GA_RelBottom, i & 1 ? 1 - size_h - (i == 1 ? 2 : 1) * im[1]->Height : 1 - size_h);
        set(&t[n++], GA_Immediate, TRUE);
        set(&t[n++], GA_RelVerify, TRUE);
        set(&t[n++], ICA_TARGET, ICTARGET_IDCMP);
        set(&t[n++], TAG_DONE, 0);
        if (!(prev = h->gads[i] = NewObjectA(NULL, (STRPTR)"buttongclass", t)))
            return FALSE;
    }
    if (!(prev = h->gads[4] = new_scroller(h, prev, FALSE, 3 - size_h, size_h - 4, im)))
        return FALSE;
    return (h->gads[5] = new_scroller(h, prev, TRUE, top + 1, -(top + 1 + 2 * im[1]->Height + size_h + 1), im)) != NULL;
}

static void close_window(struct GuideHandle *h)
{
    if (h->w)
    {
        RemoveDTObject(h->w, h->o);
        ClearMenuStrip(h->w);
        CloseWindow(h->w);
        h->w = NULL;
    }
    if (h->menu)
        FreeMenus(h->menu);
    h->menu = NULL;
    free_gadgets(h);
    if (h->vi)
        FreeVisualInfo(h->vi);
    h->vi = NULL;
    if (h->dri)
        FreeScreenDrawInfo(h->screen ? h->screen : h->pub, h->dri);
    h->dri = NULL;
    if (h->pub)
        UnlockPubScreen(NULL, h->pub);
    h->pub = NULL;
}

static BOOL open_window(struct GuideHandle *h)
{
    struct TagItem t[24];
    struct Screen *s = h->screen;
    struct Rectangle clip;
    struct Snapshot snap;
    LONG i = 0, width, height, top;
    BPTR fh;

    if (!s && !(s = h->pub = LockPubScreen(h->pubname[0] ? h->pubname : NULL)))
        return FALSE;
    if (!(h->dri = GetScreenDrawInfo(s)) || !(h->vi = GetVisualInfoA(s, NULL)) || !make_gadgets(h, s) || !(h->menu = CreateMenusA(menus, NULL)))
        return FALSE;
    set(&t[0], GTMN_NewLookMenus, TRUE);
    set(&t[1], TAG_DONE, 0);
    LayoutMenusA(h->menu, h->vi, t);

    /* as much as the display shows, below the title bar */
    width  = s->Width;
    height = s->Height;
    if (QueryOverscan(GetVPModeID(&s->ViewPort), &clip, OSCAN_TEXT))
    {
        if (width > clip.MaxX - clip.MinX + 1)
            width = clip.MaxX - clip.MinX + 1;
        if (height > clip.MaxY - clip.MinY + 1)
            height = clip.MaxY - clip.MinY + 1;
    }
    top = s->BarHeight + 1;
    set(&t[i++], s == h->pub ? WA_PubScreen : WA_CustomScreen, (ULONG)s);
    set(&t[i++], WA_Left, 0);
    set(&t[i++], WA_Top, top);
    set(&t[i++], WA_InnerWidth, width - 22);
    set(&t[i++], WA_InnerHeight, height - top - (s->WBorTop + s->Font->ta_YSize + 1) - 10);
    set(&t[i++], WA_AutoAdjust, TRUE);
    set(&t[i++], WA_MinWidth, 80);
    set(&t[i++], WA_MinHeight, 48);
    set(&t[i++], WA_MaxWidth, (ULONG)~0);
    set(&t[i++], WA_MaxHeight, (ULONG)~0);
    set(&t[i++], WA_Title, (ULONG)h->title);
    set(&t[i++], WA_IDCMP, IDCMP_NEWSIZE | IDCMP_REFRESHWINDOW | IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE | IDCMP_GADGETDOWN | IDCMP_GADGETUP |
                           IDCMP_MENUPICK | IDCMP_CLOSEWINDOW | IDCMP_RAWKEY | IDCMP_VANILLAKEY | IDCMP_IDCMPUPDATE);
    set(&t[i++], WA_Flags, WFLG_SIZEGADGET | WFLG_DRAGBAR | WFLG_DEPTHGADGET | WFLG_CLOSEGADGET | WFLG_SIZEBRIGHT | WFLG_SIZEBBOTTOM |
                           WFLG_SIMPLE_REFRESH | WFLG_NEWLOOKMENUS | (h->noactivate ? 0 : WFLG_ACTIVATE));
    set(&t[i++], WA_Gadgets, (ULONG)h->gads[0]);
    set(&t[i++], WA_HelpGroup, h->group);
    set(&t[i++], TAG_DONE, 0);
    if (!(h->w = OpenWindowTagList(NULL, t)))
        return FALSE;
    SetMenuStrip(h->w, h->menu);
    if ((fh = open_snapshot(h, "ENV:", MODE_OLDFILE)))
    {
        if (Read(fh, &snap, sizeof(snap)) == sizeof(snap) && snap.width == s->Width && snap.height == s->Height)
            ChangeWindowBox(h->w, snap.inner.Left, snap.inner.Top, snap.inner.Width + frame_width(h->w), snap.inner.Height + frame_height(h->w));
        Close(fh);
        Delay(2);
    }

    i = 0;
    set(&t[i++], GA_Left, 6);
    set(&t[i++], GA_Top, h->w->BorderTop + 1);
    set(&t[i++], GA_RelWidth, -frame_width(h->w));
    set(&t[i++], GA_RelHeight, -frame_height(h->w));
    set(&t[i++], GA_Immediate, TRUE);
    set(&t[i++], GA_RelVerify, TRUE);
    set(&t[i++], ICA_TARGET, ICTARGET_IDCMP);
    set(&t[i++], TAG_DONE, 0);
    SetDTAttrsA(h->o, NULL, NULL, t);
    AddDTObject(h->w, NULL, h->o, -1);
    return TRUE;
}

/* ---- what the window does ------------------------------------------------ */

static void send_object(struct GuideHandle *h, Msg m)
{
    DoDTMethodA(h->o, h->w, NULL, m);
}

static void trigger(struct GuideHandle *h, ULONG function, STRPTR data)
{
    struct dtTrigger t;
    t.MethodID     = DTM_TRIGGER;
    t.dtt_GInfo    = NULL;
    t.dtt_Function = function;
    t.dtt_Data     = data;
    send_object(h, (Msg)&t);
}

static void scroll_to(struct GuideHandle *h, BOOL vert, LONG top)
{
    LONG max = get(h->o, vert ? DTA_TotalVert : DTA_TotalHoriz) - get(h->o, vert ? DTA_VisibleVert : DTA_VisibleHoriz);
    struct TagItem t[2];

    if (top > max)
        top = max;
    if (top < 0)
        top = 0;
    if (top == (LONG)get(h->o, vert ? DTA_TopVert : DTA_TopHoriz))
        return;
    set(&t[0], vert ? DTA_TopVert : DTA_TopHoriz, top);
    set(&t[1], TAG_DONE, 0);
    SetDTAttrsA(h->o, h->w, NULL, t);
    set(&t[0], PGA_Top, top);
    SetGadgetAttrsA(h->gads[vert ? 5 : 4], h->w, NULL, t);
}

static void scroll_by(struct GuideHandle *h, BOOL vert, LONG n)
{
    scroll_to(h, vert, get(h->o, vert ? DTA_TopVert : DTA_TopHoriz) + n);
}

static void set_scrollers(struct GuideHandle *h)
{
    struct TagItem t[4];
    WORD v;

    for (v = 0; v < 2; v++)
    {
        set(&t[0], PGA_Total, get(h->o, v ? DTA_TotalVert : DTA_TotalHoriz));
        set(&t[1], PGA_Visible, get(h->o, v ? DTA_VisibleVert : DTA_VisibleHoriz));
        set(&t[2], PGA_Top, get(h->o, v ? DTA_TopVert : DTA_TopHoriz));
        set(&t[3], TAG_DONE, 0);
        SetGadgetAttrsA(h->gads[v ? 5 : 4], h->w, NULL, t);
    }
}

static void busy(struct GuideHandle *h, BOOL on)
{
    struct TagItem t[2];
    set(&t[0], WA_BusyPointer, on);
    set(&t[1], TAG_DONE, 0);
    SetWindowPointerA(h->w, t);
}

static void new_title(struct GuideHandle *h, CONST_STRPTR before, CONST_STRPTR s)
{
    copy(h->title, before, NAMELEN);
    append(h->title, s, NAMELEN);
    SetWindowTitles(h->w, h->title, (STRPTR)-1);
}

/* news from the object */
static void update(struct GuideHandle *h, struct TagItem *list)
{
    struct TagItem *t;

    while ((t = NextTagItem(&list)))
        switch (t->ti_Tag)
        {
            case DTA_Busy:
                busy(h, t->ti_Data != 0);
                break;
            case DTA_Title:
                new_title(h, NULL, (STRPTR)t->ti_Data);
                break;
            case DTA_ErrorString:
                new_title(h, (STRPTR)"Couldn't open ", (STRPTR)t->ti_Data);
                break;
            case LXA_GUIDE_Close:
                h->quit = TRUE;
                break;
            case DTA_Sync:
                if (t->ti_Data)
                {
                    set_scrollers(h);
                    RefreshDTObjectA(h->o, h->w, NULL, NULL);
                }
                break;
        }
}

static BOOL ask_file(struct GuideHandle *h, BOOL save, UBYTE *path)
{
    struct FileRequester *fr;
    struct TagItem t[6];
    BOOL ok = FALSE;

    if (!need(&AslBase, "asl.library", 37))
        return FALSE;
    copy(path, h->file, NAMELEN);
    *PathPart(path) = 0;
    set(&t[0], ASLFR_Window, (ULONG)h->w);
    set(&t[1], ASLFR_SleepWindow, TRUE);
    set(&t[2], ASLFR_DoSaveMode, save);
    set(&t[3], ASLFR_InitialDrawer, (ULONG)path);
    set(&t[4], ASLFR_TitleText, (ULONG)(save ? "Save As..." : "Open..."));
    set(&t[5], TAG_DONE, 0);
    if ((fr = AllocAslRequest(ASL_FileRequest, t)))
    {
        if (AslRequest(fr, NULL) && fr->fr_File && fr->fr_File[0])
        {
            copy(path, fr->fr_Drawer, NAMELEN);
            ok = AddPart(path, fr->fr_File, NAMELEN);
        }
        FreeAslRequest(fr);
    }
    return ok;
}

static void menu_command(struct GuideHandle *h, ULONG c)
{
    struct Window *w = h->w;
    UBYTE path[NAMELEN];

    switch (c)
    {
        case 'O':
            if (ask_file(h, FALSE, path))
            {
                struct dtGoto g;
                append(path, (STRPTR)"/Main", NAMELEN);
                g.MethodID     = DTM_GOTO;
                g.dtg_GInfo    = NULL;
                g.dtg_NodeName = path;
                g.dtg_AttrList = NULL;
                send_object(h, (Msg)&g);
            }
            break;

        case 'A':
            if (ask_file(h, TRUE, path))
            {
                BPTR fh = Open(path, MODE_NEWFILE);
                if (fh)
                {
                    struct dtWrite m;
                    m.MethodID       = DTM_WRITE;
                    m.dtw_GInfo      = NULL;
                    m.dtw_FileHandle = fh;
                    m.dtw_Mode       = DTWM_IFF;
                    m.dtw_AttrList   = NULL;
                    send_object(h, (Msg)&m);
                    Close(fh);
                }
            }
            break;

        case 'P':
        {
            struct dtPrint m;
            m.MethodID     = DTM_PRINT;
            m.dtp_GInfo    = NULL;
            m.dtp_PIO      = NULL;
            m.dtp_AttrList = NULL;
            send_object(h, (Msg)&m);
            break;
        }

        case '?':
        {
            struct EasyStruct es;
            ULONG args[1];
            es.es_StructSize   = sizeof(es);
            es.es_Flags        = 0;
            es.es_Title        = (STRPTR)"AmigaGuide";
            es.es_TextFormat   = (STRPTR)"AmigaGuide\nof lxa, by the lxa authors\n\n%s";
            es.es_GadgetFormat = (STRPTR)"Continue";
            args[0] = (ULONG)h->file;
            EasyRequestArgs(w, &es, NULL, args);
            break;
        }

        case 'Q':
            h->quit = TRUE;
            break;

        case 'C':
        case ']':
        {
            struct dtGeneral m;
            m.MethodID  = c == 'C' ? DTM_COPY : DTM_CLEARSELECTED;
            m.dtg_GInfo = NULL;
            send_object(h, (Msg)&m);
            break;
        }

        case 'D':
            save_snapshot(h);
            break;

        case 1:
            ChangeWindowBox(w, w->LeftEdge, w->TopEdge, w->MinWidth, w->MinHeight);
            break;

        case 2:                         /* 80 characters, 24 lines */
        {
            struct Screen *s = w->WScreen;
            LONG wd = 80 * GfxBase->DefaultFont->tf_XSize + frame_width(w), ht = 24 * GfxBase->DefaultFont->tf_YSize + 2 + w->BorderTop + w->BorderBottom;
            LONG x = w->LeftEdge, y = w->TopEdge;
            if (wd > s->Width)      wd = s->Width;
            if (ht > s->Height)     ht = s->Height;
            if (x + wd > s->Width)  x = s->Width - wd;
            if (y + ht > s->Height) y = s->Height - ht;
            ChangeWindowBox(w, x, y, wd, ht);
            break;
        }

        case 3:
            ChangeWindowBox(w, 0, 0, w->WScreen->Width, w->WScreen->Height);
            break;
    }
}

static void raw_key(struct GuideHandle *h, UWORD code, UWORD qualifier)
{
    BOOL page = (qualifier & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT | IEQUALIFIER_LALT | IEQUALIFIER_RALT)) != 0;
    LONG vis;

    switch (code)
    {
        case CURSORUP:
        case CURSORDOWN:
            vis = get(h->o, DTA_VisibleVert);
            if (qualifier & (IEQUALIFIER_LALT | IEQUALIFIER_RALT))
                scroll_to(h, TRUE, code == CURSORUP ? 0 : 0x3fffffff);
            else
                scroll_by(h, TRUE, (code == CURSORUP ? -1 : 1) * (page ? (vis > 1 ? vis - 1 : 1) : 1));
            break;
        case CURSORLEFT:
        case CURSORRIGHT:
            vis = get(h->o, DTA_VisibleHoriz);
            scroll_by(h, FALSE, (code == CURSORLEFT ? -1 : 1) * (page ? vis : 8));
            break;
    }
}

static void vanilla_key(struct GuideHandle *h, UWORD code, UWORD qualifier)
{
    LONG vis = get(h->o, DTA_VisibleVert);

    switch (code)
    {
        case 27:
        case 'q':
        case 'Q':
            h->quit = TRUE;
            break;
        case ' ':
            scroll_by(h, TRUE, vis > 1 ? vis - 1 : 1);
            break;
        case 8:
            scroll_by(h, TRUE, vis > 1 ? 1 - vis : -1);
            break;
        case 9:
            trigger(h, qualifier & (IEQUALIFIER_LSHIFT | IEQUALIFIER_RSHIFT) ? STM_PREV_FIELD : STM_NEXT_FIELD, NULL);
            break;
        case 13:
            trigger(h, STM_ACTIVATE_FIELD, NULL);
            break;
        case '<':
            trigger(h, STM_BROWSE_PREV, NULL);
            break;
        case '>':
            trigger(h, STM_BROWSE_NEXT, NULL);
            break;
    }
}

static void arrow(struct GuideHandle *h, WORD id)
{
    if (id == GID_UP || id == GID_DOWN)
        scroll_by(h, TRUE, id == GID_UP ? -1 : 1);
    else
        scroll_by(h, FALSE, id == GID_LEFT ? -8 : 8);
}

static void window_messages(struct GuideHandle *h)
{
    struct IntuiMessage *m;

    while (h->w && !h->quit && (m = (struct IntuiMessage *)GetMsg(h->w->UserPort)))
    {
        ULONG class = m->Class;
        UWORD code = m->Code, qualifier = m->Qualifier;
        APTR  ia = m->IAddress;

        if (class == IDCMP_IDCMPUPDATE)         /* the tags are only good until the reply */
        {
            struct TagItem *list = ia, *top;
            LONG id = GetTagData(GA_ID, 0, list);
            if ((top = FindTagItem(SCROLL_VERT, list)) || (top = FindTagItem(SCROLL_HORIZ, list)))
                scroll_to(h, top->ti_Tag == SCROLL_VERT, top->ti_Data);
            else if (id >= GID_LEFT && id <= GID_DOWN)
                arrow(h, id);
            else if (id >= 0)           /* negative: an arrow that is not pointed at */
                update(h, list);
            ReplyMsg(&m->ExecMessage);
            continue;
        }
        ReplyMsg(&m->ExecMessage);
        switch (class)
        {
            case IDCMP_CLOSEWINDOW:
                h->quit = TRUE;
                break;
            case IDCMP_REFRESHWINDOW:
                BeginRefresh(h->w);
                EndRefresh(h->w, TRUE);
                RefreshDTObjectA(h->o, h->w, NULL, NULL);
                break;
            case IDCMP_RAWKEY:
                raw_key(h, code, qualifier);
                break;
            case IDCMP_VANILLAKEY:
                vanilla_key(h, code, qualifier);
                break;
            case IDCMP_MENUPICK:
                while (code != MENUNULL && !h->quit)
                {
                    struct MenuItem *i = ItemAddress(h->menu, code);
                    UWORD next = i ? i->NextSelect : MENUNULL;
                    if (i)
                        menu_command(h, (ULONG)GTMENUITEM_USERDATA(i));
                    code = next;
                }
                break;
        }
    }
    if (h->quit)
    {
        h->quit = FALSE;
        close_window(h);
    }
}

/* ---- commands ------------------------------------------------------------ */

static BOOL command_is(CONST_STRPTR c, const char *name)
{
    LONG i;
    while (*c == ' ')
        c++;
    for (i = 0; name[i]; i++)
        if (ToUpper(c[i]) != (UBYTE)name[i])
            return FALSE;
    return c[i] == 0 || c[i] == ' ';
}

static void run_command(struct GuideHandle *h, STRPTR text)
{
    if (command_is(text, "QUIT"))
        close_window(h);
    else if (command_is(text, "LINK") || command_is(text, "ALINK"))
    {
        if (!h->w)
        {
            if (!open_window(h))
            {
                close_window(h);
                tell(h, ToolStatusID, RETURN_FAIL, HTERR_CANT_OPEN_WINDOW, NULL);
                return;
            }
        }
        else if (!h->noactivate)
        {
            WindowToFront(h->w);
            ActivateWindow(h->w);
        }
        trigger(h, STM_COMMAND, text);
    }
    else if (h->w && !command_is(text, "CLOSE"))      /* 3.1 leaves the window open */
        trigger(h, STM_COMMAND, text);
}

/* ARexx commands are the names of the object's trigger methods */
static void rexx_command(struct GuideHandle *h, STRPTR text)
{
    struct DTMethod *m = (struct DTMethod *)get(h->o, DTA_TriggerMethods);

    for (; h->w && m && m->dtm_Label; m++)
        if (command_is(text, (const char *)m->dtm_Command))
        {
            trigger(h, m->dtm_Method, NULL);
            break;
        }
}

static struct MsgPort *public_port(UBYTE *name)
{
    struct MsgPort *p = CreateMsgPort();
    if (p)
    {
        p->mp_Node.ln_Name = (char *)name;
        AddPort(p);
    }
    return p;
}

static void remove_port(struct MsgPort *p)
{
    struct Message *m;
    Forbid();
    if (p->mp_Node.ln_Name)
        RemPort(p);
    while ((m = GetMsg(p)))
        ReplyMsg(m);
    DeleteMsgPort(p);
    Permit();
}

/* the guide's object, and its page for the first window */
static BOOL load(struct GuideHandle *h)
{
    struct TagItem t[8];
    struct Screen *s;
    BPTR old = 0;
    LONG i = 0;

    h->error = HTERR_CANT_OPEN_DATABASE;
    if (!need(&DataTypesBase, "datatypes.library", 39) || !need(&GadToolsBase, "gadtools.library", 39))
        return FALSE;
    if (!h->file[0])
        return FALSE;
    if (!h->screen)
    {
        if (!(s = LockPubScreen(h->pubname[0] ? h->pubname : NULL)))
        {
            h->error = HTERR_CANT_OPEN_WINDOW;
            return FALSE;
        }
        UnlockPubScreen(NULL, s);
    }
    set(&t[i++], DTA_SourceType, DTST_FILE);
    set(&t[i++], DTA_GroupID, GID_DOCUMENT);
    set(&t[i++], LXA_GUIDE_HelpGroup, h->group);
    set(&t[i++], LXA_GUIDE_RexxPort, (ULONG)h->rexxname);
    if (h->node[0])
        set(&t[i++], DTA_NodeName, (ULONG)h->node);
    set(&t[i++], TAG_DONE, 0);
    if (h->lock)
        old = CurrentDir(h->lock);
    h->o = NewDTObjectA((APTR)h->file, t);
    if (h->lock)
        CurrentDir(old);
    return h->o != NULL;
}

static void free_handle(struct GuideHandle *h)
{
    struct AmigaGuideMsg *m;

    if (h->client)
    {
        while ((m = (struct AmigaGuideMsg *)GetMsg(h->client)))
            FreeVec(m);
        DeleteMsgPort(h->client);
    }
    if (h->lock)
        UnLock(h->lock);
    FreeVec(h);
}

/* the process of OpenAmigaGuideAsyncA() */
static void guide_process(void)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    struct GuideHandle *h;
    struct GuideCmd *c, *last = NULL;
    struct RexxMsg *rx;
    struct MsgPort *port;

    Forbid();
    h = me->pr_Task.tc_UserData;
    Permit();
    port = CreateMsgPort();
    h->port = port;
    Signal(h->parent, SIGF_SINGLE);
    if (!port)
        return;

    if (!load(h))
    {
        h->failed = TRUE;
        tell(h, ToolStatusID, RETURN_FAIL, h->error, NULL);
        tell(h, StartupMsgID, 0, 0, NULL);
    }
    else
    {
        if (h->portname[0])
        {
            port->mp_Node.ln_Name = (char *)h->portname;
            AddPort(port);
            h->rexx = public_port(h->rexxname);
        }
        tell(h, ActiveToolID, 0, 0, NULL);
    }

    while (!last)
    {
        Wait(1UL << port->mp_SigBit | (h->w ? 1UL << h->w->UserPort->mp_SigBit : 0) | (h->rexx ? 1UL << h->rexx->mp_SigBit : 0));
        if (h->w)
            window_messages(h);
        while (h->rexx && (rx = (struct RexxMsg *)GetMsg(h->rexx)))
        {
            rx->rm_Result1 = rx->rm_Result2 = 0;
            if (!h->failed && rx->rm_Args[0])
                rexx_command(h, rx->rm_Args[0]);
            ReplyMsg(&rx->rm_Node);
        }
        while (!last && (c = (struct GuideCmd *)GetMsg(port)))
        {
            if (c->msg.mn_ReplyPort)
                last = c;
            else
            {
                run_command(h, c->text);
                tell(h, ToolCmdReplyID, 0, 0, c);
                FreeVec(c);
            }
        }
    }

    close_window(h);
    if (h->o)
        DisposeDTObject(h->o);
    h->o = NULL;
    if (h->rexx)
        remove_port(h->rexx);
    Forbid();                           /* until the process is gone */
    while ((c = (struct GuideCmd *)GetMsg(port)))
        FreeVec(c);
    if (port->mp_Node.ln_Name)
        RemPort(port);
    DeleteMsgPort(port);
    h->port = NULL;
    ReplyMsg(&last->msg);
}

/* ---- open and close ------------------------------------------------------ */

static struct GuideHandle *new_handle(struct NewAmigaGuide *n, struct TagItem *tags)
{
    struct GuideHandle *h;

    if (!n || !(h = AllocVec(sizeof(*h), MEMF_PUBLIC | MEMF_CLEAR)))
    {
        SetIoErr(HTERR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    copy(h->file, n->nag_Name, sizeof(h->file));
    copy(h->node, n->nag_Node, sizeof(h->node));
    copy(h->pubname, n->nag_PubScreen, sizeof(h->pubname));
    h->lock       = DupLock(n->nag_Lock ? n->nag_Lock : ((struct Process *)FindTask(NULL))->pr_CurrentDir);
    h->screen     = n->nag_Screen;
    h->context    = n->nag_Context;
    h->line       = n->nag_Line;
    h->noactivate = (n->nag_Flags & HTF_NOACTIVATE) != 0;
    h->group = GetTagData(AGA_HelpGroup, GetTagData(AGA_HelpGroup, 0, n->nag_Extens), tags);
    if (!h->group)
        h->group = GetUniqueID();
    if (n->nag_ClientPort && n->nag_ClientPort[0])
    {
        LONG i;
        Forbid();                       /* the first number that is free */
        for (i = 1; i < 1000; i++)
        {
            copy(h->portname, n->nag_ClientPort, 48);
            append(h->portname, (STRPTR)".", sizeof(h->portname));
            append_number(h->portname, i, sizeof(h->portname));
            if (!FindPort(h->portname))
                break;
        }
        Permit();
        copy(h->rexxname, h->portname, sizeof(h->rexxname));
        append(h->rexxname, (STRPTR)".1", sizeof(h->rexxname));
    }
    return h;
}

/* -54: returns when the user has closed the window */
APTR _amigaguide_OpenAmigaGuideA ( register struct Library *AmigaGuideBase __asm("a6"),
                                   register struct NewAmigaGuide *nag __asm("a0"),
                                   register struct TagItem *tags __asm("a1") )
{
    struct GuideHandle *h = new_handle(nag, tags);

    if (!h)
        return NULL;
    if (!load(h))
    {
        SetIoErr(h->error);
        return h;
    }
    if (!open_window(h))
        h->error = HTERR_CANT_OPEN_WINDOW;
    else
    {
        h->error = 0;
        if (h->line > 1)
        {
            struct TagItem t[2];
            set(&t[0], DTA_TopVert, h->line - 1);
            set(&t[1], TAG_DONE, 0);
            SetDTAttrsA(h->o, NULL, NULL, t);
        }
    }
    while (h->w && !h->error)
    {
        WaitPort(h->w->UserPort);
        window_messages(h);
    }
    close_window(h);
    DisposeDTObject(h->o);
    h->o = NULL;
    SetIoErr(h->error);
    return h;
}

/* -60 */
APTR _amigaguide_OpenAmigaGuideAsyncA ( register struct Library *AmigaGuideBase __asm("a6"),
                                        register struct NewAmigaGuide *nag __asm("a0"),
                                        register ULONG attrs __asm("d0") )
{
    struct GuideHandle *h = new_handle(nag, (struct TagItem *)attrs);
    struct Process *p = NULL;
    struct TagItem t[10];

    if (!h)
        return NULL;
    h->async  = TRUE;
    h->parent = FindTask(NULL);
    if ((h->client = CreateMsgPort()))
    {
        set(&t[0], NP_Entry, (ULONG)guide_process);
        set(&t[1], NP_Name, (ULONG)"AmigaGuide\256 (amigaguide.library)");
        set(&t[2], NP_StackSize, 16384);
        set(&t[3], NP_CopyVars, FALSE);
        set(&t[4], NP_Input, 0);
        set(&t[5], NP_Output, 0);
        set(&t[6], NP_CloseInput, FALSE);
        set(&t[7], NP_CloseOutput, FALSE);
        set(&t[8], TAG_DONE, 0);
        SetSignal(0, SIGF_SINGLE);
        Forbid();
        if ((p = CreateNewProc(t)))
            p->pr_Task.tc_UserData = h;
        Permit();
        if (p)
            Wait(SIGF_SINGLE);
    }
    if (!h->port)
    {
        free_handle(h);
        SetIoErr(HTERR_NOT_ENOUGH_MEMORY);
        return NULL;
    }
    return h;
}

/* -66 */
void _amigaguide_CloseAmigaGuide ( register struct Library *AmigaGuideBase __asm("a6"),
                                   register APTR handle __asm("a0") )
{
    struct GuideHandle *h = handle;
    struct GuideCmd c;

    if (!h)
        return;
    if (h->port && (c.msg.mn_ReplyPort = CreateMsgPort()))
    {
        PutMsg(h->port, &c.msg);
        WaitPort(c.msg.mn_ReplyPort);
        DeleteMsgPort(c.msg.mn_ReplyPort);
    }
    free_handle(h);
}

/* -72 */
ULONG _amigaguide_AmigaGuideSignal ( register struct Library *AmigaGuideBase __asm("a6"),
                                     register APTR handle __asm("a0") )
{
    struct GuideHandle *h = handle;
    return h && h->client ? 1UL << h->client->mp_SigBit : 0;
}

/* -78 */
struct AmigaGuideMsg * _amigaguide_GetAmigaGuideMsg ( register struct Library *AmigaGuideBase __asm("a6"),
                                                       register APTR handle __asm("a0") )
{
    struct GuideHandle *h = handle;
    return h && h->client ? (struct AmigaGuideMsg *)GetMsg(h->client) : NULL;
}

/* -84 */
void _amigaguide_ReplyAmigaGuideMsg ( register struct Library *AmigaGuideBase __asm("a6"),
                                      register struct AmigaGuideMsg *msg __asm("a0") )
{
    if (msg)
        FreeVec(msg);
}

/* ---- contexts and commands ----------------------------------------------- */

/* -90 */
LONG _amigaguide_SetAmigaGuideContextA ( register struct Library *AmigaGuideBase __asm("a6"),
                                         register APTR handle __asm("a0"),
                                         register ULONG context __asm("d0"),
                                         register ULONG attrs __asm("d1") )
{
    struct GuideHandle *h = handle;
    ULONG i;

    if (!h || !h->context)
        return FALSE;
    for (i = 0; i < context; i++)
        if (!h->context[i])
            return FALSE;
    if (!h->context[context])
        return FALSE;
    h->context_id = context;
    return TRUE;
}

static LONG send_command(struct GuideHandle *h, CONST_STRPTR text, CONST_STRPTR more)
{
    LONG len = length(text) + length(more);
    struct GuideCmd *c;

    if (!h || !h->port || h->failed || !(c = AllocVec(sizeof(*c) + len, MEMF_PUBLIC | MEMF_CLEAR)))
        return FALSE;
    c->len = len;
    copy(c->text, text, len + 1);
    append(c->text, more, len + 1);
    PutMsg(h->port, &c->msg);
    return TRUE;
}

/* -96 */
LONG _amigaguide_SendAmigaGuideContextA ( register struct Library *AmigaGuideBase __asm("a6"),
                                          register APTR handle __asm("a0"),
                                          register ULONG attrs __asm("d0") )
{
    struct GuideHandle *h = handle;

    if (!h || !h->context || !h->context[h->context_id])
        return FALSE;
    return send_command(h, (STRPTR)"LINK ", h->context[h->context_id]);
}

/* -102 */
LONG _amigaguide_SendAmigaGuideCmdA ( register struct Library *AmigaGuideBase __asm("a6"),
                                      register APTR handle __asm("a0"),
                                      register STRPTR cmd __asm("d0"),
                                      register ULONG attrs __asm("d1") )
{
    /* out of the registers that the calls below need */
    struct Library *base = AmigaGuideBase;
    struct GuideHandle *h = handle;
    STRPTR text = cmd;
    struct TagItem *t = FindTagItem(AGA_Context, (struct TagItem *)attrs);

    if (t)
        return _amigaguide_SetAmigaGuideContextA(base, h, t->ti_Data, 0) &&
               _amigaguide_SendAmigaGuideContextA(base, h, 0);
    return text ? send_command(h, text, NULL) : FALSE;
}

/* ---- attributes ---------------------------------------------------------- */

/* -108 */
LONG _amigaguide_SetAmigaGuideAttrsA ( register struct Library *AmigaGuideBase __asm("a6"),
                                       register APTR handle __asm("a0"),
                                       register struct TagItem *tags __asm("a1") )
{
    struct GuideHandle *h = handle;
    struct TagItem *t, *list = tags;
    LONG n = 0;

    while (h && (t = NextTagItem(&list)))
        if (t->ti_Tag == AGA_Activate)
        {
            h->noactivate = !t->ti_Data;
            n++;
        }
    return n;
}

/* -114: only the list of cross references can be had, as on 3.1 */
LONG _amigaguide_GetAmigaGuideAttr ( register struct Library *AmigaGuideBase __asm("a6"),
                                     register ULONG tag __asm("d0"),
                                     register APTR handle __asm("a0"),
                                     register ULONG *storage __asm("a1") )
{
    if (!storage || (tag != AGA_XRefList && tag != LXA_AGA_Shared))
        return FALSE;
    *storage = tag == AGA_XRefList ? (ULONG)&shared.xrefs : (ULONG)&shared;
    return TRUE;
}

/* -36 */
LONG _amigaguide_LockAmigaGuideBase ( register struct Library *AmigaGuideBase __asm("a6"),
                                      register APTR handle __asm("a0") )
{
    ObtainSemaphore(&shared.lock);
    return (LONG)&shared.lock;
}

/* -42 */
void _amigaguide_UnlockAmigaGuideBase ( register struct Library *AmigaGuideBase __asm("a6"),
                                        register LONG key __asm("d0") )
{
    if (key)
        ReleaseSemaphore((struct SignalSemaphore *)key);
}

/* ---- cross references ---------------------------------------------------- */

/* the next word of a line, or what stands in quotes */
static LONG next_word(UBYTE **s, UBYTE *to, LONG max)
{
    UBYTE *p = *s;
    LONG n = 0;
    BOOL quote;

    while (*p == ' ' || *p == '\t')
        p++;
    if ((quote = *p == '"'))
        p++;
    while (*p && *p != '\n' && (quote ? *p != '"' : *p != ' ' && *p != '\t'))
    {
        if (n < max - 1)
            to[n++] = *p;
        p++;
    }
    if (quote && *p == '"')
        p++;
    to[n] = 0;
    *s = p;
    return n;
}

static struct XRef *find_xref(CONST_STRPTR name)
{
    struct XRef *x;
    for (x = (struct XRef *)shared.xrefs.lh_Head; x->xr_Node.ln_Succ; x = (struct XRef *)x->xr_Node.ln_Succ)
        if (!Stricmp(x->xr_Name, name))
            return x;
    return NULL;
}

/* "name" "file" line type */
static BOOL add_xref(UBYTE *line)
{
    UBYTE name[128], file[NAMELEN], num[16];
    struct XRef *x;
    LONG v, n, f;

    if (*line != '"' || !(n = next_word(&line, name, sizeof(name))) || !(f = next_word(&line, file, sizeof(file))))
        return FALSE;
    if (find_xref(name))
        return TRUE;
    if (!(x = AllocVec(sizeof(*x) + n + f + 2, MEMF_PUBLIC | MEMF_CLEAR)))
        return FALSE;
    x->xr_Name = (STRPTR)(x + 1);
    x->xr_File = x->xr_Name + n + 1;
    copy(x->xr_Name, name, n + 1);
    copy(x->xr_File, file, f + 1);
    x->xr_Node.ln_Name = (char *)x->xr_Name;
    if (next_word(&line, num, sizeof(num)) && StrToLong(num, &v) > 0)
        x->xr_Line = v;
    if (next_word(&line, num, sizeof(num)) && StrToLong(num, &v) > 0)
        x->xr_Node.ln_Type = v;
    AddTail(&shared.xrefs, &x->xr_Node);
    return TRUE;
}

/* -126: 1 loaded, 2 was loaded before, 0 error */
LONG _amigaguide_LoadXRef ( register struct Library *AmigaGuideBase __asm("a6"),
                            register BPTR dir __asm("a0"),
                            register STRPTR file __asm("a1") )
{
    BPTR lock = dir;                    /* out of the scratch registers */
    STRPTR name = file;
    UBYTE line[512];
    struct Node *n;
    BPTR old = 0, fh;
    LONG r = 0;

    if (!name)
    {
        SetIoErr(ERROR_INVALID_COMPONENT_NAME);
        return 0;
    }
    ObtainSemaphore(&shared.lock);
    if (FindName(&loaded, name))
        r = 2;
    else
    {
        if (lock)
            old = CurrentDir(lock);
        fh = Open(name, MODE_OLDFILE);
        if (lock)
            CurrentDir(old);
        if (fh)
        {
            if (FGets(fh, line, sizeof(line) - 1) && !Strnicmp(line, (STRPTR)"XREF:", 5))
            {
                while (FGets(fh, line, sizeof(line) - 1) && line[0] != '#' && add_xref(line))
                    ;
                if ((n = AllocVec(sizeof(*n) + length(name) + 1, MEMF_PUBLIC | MEMF_CLEAR)))
                {
                    n->ln_Name = (char *)(n + 1);
                    copy((UBYTE *)n->ln_Name, name, length(name) + 1);
                    AddTail(&loaded, n);
                }
                r = 1;
            }
            Close(fh);
            SetIoErr(0);
        }
    }
    ReleaseSemaphore(&shared.lock);
    return r;
}

/* -132 */
void _amigaguide_ExpungeXRef ( register struct Library *AmigaGuideBase __asm("a6") )
{
    struct Node *n;

    ObtainSemaphore(&shared.lock);
    while ((n = RemHead(&shared.xrefs)))
        FreeVec(n);
    while ((n = RemHead(&loaded)))
        FreeVec(n);
    ReleaseSemaphore(&shared.lock);
}

/* ---- programs that supply pages ------------------------------------------ */

/* -138: the host is asked for the page "Main" first and must know it */
APTR _amigaguide_AddAmigaGuideHostA ( register struct Library *AmigaGuideBase __asm("a6"),
                                      register struct Hook *dispatcher __asm("a0"),
                                      register STRPTR hostname __asm("d0"),
                                      register struct TagItem *tags __asm("a1") )
{
    struct Hook *hook = dispatcher;     /* out of the scratch registers */
    STRPTR name = hostname;
    struct GuideHost *h;
    struct opFindHost m;
    struct TagItem t[2];

    if (!hook || !name || !(h = AllocVec(sizeof(*h) + length(name) + 1, MEMF_PUBLIC | MEMF_CLEAR)))
        return NULL;
    h->node.ln_Name = (char *)(h + 1);
    copy((UBYTE *)h->node.ln_Name, name, length(name) + 1);
    h->host.agh_Dispatcher = *hook;
    set(&t[0], HTNA_HelpGroup, 0);
    set(&t[1], TAG_DONE, 0);
    m.MethodID  = HM_FINDNODE;
    m.ofh_Attrs = t;
    m.ofh_Node  = m.ofh_Title = (STRPTR)"Main";
    m.ofh_TOC   = m.ofh_Next = m.ofh_Prev = NULL;
    ObtainSemaphore(&shared.lock);
    if (!CallHookPkt(&h->host.agh_Dispatcher, h->node.ln_Name, &m) || FindName(&shared.hosts, (STRPTR)h->node.ln_Name))
    {
        ReleaseSemaphore(&shared.lock);
        FreeVec(h);
        return NULL;
    }
    AddTail(&shared.hosts, &h->node);
    ReleaseSemaphore(&shared.lock);
    return &h->host;
}

/* -144: how many still use it; 0: it is gone */
LONG _amigaguide_RemoveAmigaGuideHostA ( register struct Library *AmigaGuideBase __asm("a6"),
                                         register APTR handle __asm("a0"),
                                         register struct TagItem *tags __asm("a1") )
{
    APTR host = handle;                 /* out of the scratch registers */
    struct GuideHost *h;
    LONG use = -1;

    ObtainSemaphore(&shared.lock);
    for (h = (struct GuideHost *)shared.hosts.lh_Head; h->node.ln_Succ; h = (struct GuideHost *)h->node.ln_Succ)
        if (&h->host == host)
        {
            if (!(use = h->host.agh_UseCnt))
            {
                Remove(&h->node);
                FreeVec(h);
            }
            break;
        }
    ReleaseSemaphore(&shared.lock);
    return use;
}

/* -210 */
STRPTR _amigaguide_GetAmigaGuideString ( register struct Library *AmigaGuideBase __asm("a6"),
                                         register ULONG id __asm("d0") )
{
    static const char * const text[] =
    {
        "Not enough memory", "Can't open database", "Can't find node", "Can't open node", "Can't open window", "Invalid command",
        "Can't complete", "Port closed", "Can't create port", "Can't search in search document", "Can't set bookmark",
        "Can't load bookmark", "Can't open output", "Keyword not found in cross-reference table"
    };
    return id >= HTERR_NOT_ENOUGH_MEMORY && id <= HTERR_KEYWORD_NOT_FOUND ? (STRPTR)text[id - HTERR_NOT_ENOUGH_MEMORY] : NULL;
}

/* ---- ARexx --------------------------------------------------------------- */

/* D0 = error, A0 = result string: what ARexx expects of a function library */
static ULONG rexx_host(struct Library *AmigaGuideBase, struct RexxMsg *m, STRPTR *result)
{
    LONG n = m->rm_Action & RXARGMASK;
    UBYTE text[512];
    struct XRef *x;

    *result = NULL;
    text[0] = 0;
    if (!need(&RexxSysBase, "rexxsyslib.library", 36))
        return 12;
    if (!Stricmp(m->rm_Args[0], (STRPTR)"LOADXREF"))
    {
        if (n != 1 || !m->rm_Args[1])
            return 17;
        append_number(text, _amigaguide_LoadXRef(AmigaGuideBase, 0, m->rm_Args[1]) != 0, sizeof(text));
    }
    else if (!Stricmp(m->rm_Args[0], (STRPTR)"GETXREF"))
    {
        if (n != 1 || !m->rm_Args[1])
            return 17;
        ObtainSemaphoreShared(&shared.lock);
        if ((x = find_xref(m->rm_Args[1])))
        {
            copy(text, (STRPTR)"\"", sizeof(text));
            append(text, x->xr_Name, sizeof(text));
            append(text, (STRPTR)"\" \"", sizeof(text));
            append(text, x->xr_File, sizeof(text));
            append(text, (STRPTR)"\" ", sizeof(text));
            append_number(text, x->xr_Node.ln_Type, sizeof(text));
            append(text, (STRPTR)" ", sizeof(text));
            append_number(text, x->xr_Line, sizeof(text));
        }
        else
            append_number(text, RETURN_ERROR, sizeof(text));
        ReleaseSemaphore(&shared.lock);
    }
    else if (!Stricmp(m->rm_Args[0], (STRPTR)"SHOWNODE"))
    {
        struct NewAmigaGuide nag;
        struct GuideHandle *h;
        UBYTE *z = (UBYTE *)&nag;
        LONG i, error = 0;

        if (n != 5)
            return 17;
        for (i = 0; i < (LONG)sizeof(nag); i++)
            z[i] = 0;
        nag.nag_PubScreen = m->rm_Args[1];
        nag.nag_Name      = m->rm_Args[2];
        nag.nag_Node      = m->rm_Args[3];
        if (m->rm_Args[4])
            StrToLong(m->rm_Args[4], &nag.nag_Line);
        if (nag.nag_Name && nag.nag_Name[0])
        {
            if ((h = _amigaguide_OpenAmigaGuideA(AmigaGuideBase, &nag, NULL)))
            {
                error = h->error;
                _amigaguide_CloseAmigaGuide(AmigaGuideBase, h);
            }
            else
                error = HTERR_NOT_ENOUGH_MEMORY;
        }
        append_number(text, error != 0, sizeof(text));
    }
    else
        return 1;
    if (!(*result = (STRPTR)CreateArgstring(text, length(text))))
        return 3;
    return 0;
}

ULONG __attribute__((used)) _amigaguide_rexx_host2(struct RexxMsg *m, struct Library *base, STRPTR *result)
{
    return rexx_host(base, m, result);
}

/* -30: called with the message in A0; results in D0 and A0 */
ULONG _amigaguide_RexxHost(void);
__asm(
"       .globl  __amigaguide_RexxHost\n"
"__amigaguide_RexxHost:\n"
"       subq.l  #4,sp\n"
"       pea     (sp)\n"
"       move.l  a6,-(sp)\n"
"       move.l  a0,-(sp)\n"
"       jsr     __amigaguide_rexx_host2\n"
"       lea     12(sp),sp\n"
"       move.l  (sp)+,a0\n"
"       rts\n"
);

/*
 * Library structure definitions
 */

struct MyDataInit
{
    UWORD ln_Type_Init     ; UWORD ln_Type_Offset     ; UWORD ln_Type_Content     ;
    UBYTE ln_Name_Init     ; UBYTE ln_Name_Offset     ; ULONG ln_Name_Content     ;
    UWORD lib_Flags_Init   ; UWORD lib_Flags_Offset   ; UWORD lib_Flags_Content   ;
    UWORD lib_Version_Init ; UWORD lib_Version_Offset ; UWORD lib_Version_Content ;
    UWORD lib_Revision_Init; UWORD lib_Revision_Offset; UWORD lib_Revision_Content;
    UBYTE lib_IdString_Init; UBYTE lib_IdString_Offset; ULONG lib_IdString_Content;
    ULONG ENDMARK;
};

extern APTR              __g_lxa_amigaguide_FuncTab [];
extern struct MyDataInit __g_lxa_amigaguide_DataTab;
extern struct InitTable  __g_lxa_amigaguide_InitTab;
extern APTR              __g_lxa_amigaguide_EndResident;

static struct Resident __aligned ROMTag =
{
    RTC_MATCHWORD,                        // UWORD rt_MatchWord
    &ROMTag,                              // struct Resident *rt_MatchTag
    &__g_lxa_amigaguide_EndResident,      // APTR  rt_EndSkip
    RTF_AUTOINIT,                         // UBYTE rt_Flags
    VERSION,                              // UBYTE rt_Version
    NT_LIBRARY,                           // UBYTE rt_Type
    0,                                    // BYTE  rt_Pri
    &_g_amigaguide_ExLibName[0],          // char  *rt_Name
    &_g_amigaguide_ExLibID[0],            // char  *rt_IdString
    &__g_lxa_amigaguide_InitTab           // APTR  rt_Init
};

APTR __g_lxa_amigaguide_EndResident;
struct Resident *__lxa_amigaguide_ROMTag = &ROMTag;

struct InitTable __g_lxa_amigaguide_InitTab =
{
    (ULONG)               sizeof(struct Library),
    (APTR              *) &__g_lxa_amigaguide_FuncTab[0],
    (APTR)                &__g_lxa_amigaguide_DataTab,
    (APTR)                __g_lxa_amigaguide_InitLib
};

/*
 * Function table
 *
 * Standard library functions at -6 through -24
 * Then API functions starting at -30
 * Last entry at -210: GetAmigaGuideString
 * Total: 4 standard + 31 API = 35 vectors
 */
APTR __g_lxa_amigaguide_FuncTab [] =
{
    __g_lxa_amigaguide_OpenLib,              // -6   Open
    __g_lxa_amigaguide_CloseLib,             // -12  Close
    __g_lxa_amigaguide_ExpungeLib,           // -18  Expunge
    __g_lxa_amigaguide_ExtFuncLib,           // -24  Reserved
    /* API functions starting at -30 */
    _amigaguide_RexxHost,                    // -30  ARexx function host
    _amigaguide_LockAmigaGuideBase,          // -36  LockAmigaGuideBase
    _amigaguide_UnlockAmigaGuideBase,        // -42  UnlockAmigaGuideBase
    _amigaguide_Reserved,                    // -48  ExpungeDataBases (private)
    _amigaguide_OpenAmigaGuideA,             // -54  OpenAmigaGuideA
    _amigaguide_OpenAmigaGuideAsyncA,        // -60  OpenAmigaGuideAsyncA
    _amigaguide_CloseAmigaGuide,             // -66  CloseAmigaGuide
    _amigaguide_AmigaGuideSignal,            // -72  AmigaGuideSignal
    _amigaguide_GetAmigaGuideMsg,            // -78  GetAmigaGuideMsg
    _amigaguide_ReplyAmigaGuideMsg,          // -84  ReplyAmigaGuideMsg
    _amigaguide_SetAmigaGuideContextA,       // -90  SetAmigaGuideContextA
    _amigaguide_SendAmigaGuideContextA,      // -96  SendAmigaGuideContextA
    _amigaguide_SendAmigaGuideCmdA,          // -102 SendAmigaGuideCmdA
    _amigaguide_SetAmigaGuideAttrsA,         // -108 SetAmigaGuideAttrsA
    _amigaguide_GetAmigaGuideAttr,           // -114 GetAmigaGuideAttr
    _amigaguide_Reserved,                    // -120 SetAmigaGuideHook (private)
    _amigaguide_LoadXRef,                    // -126 LoadXRef
    _amigaguide_ExpungeXRef,                 // -132 ExpungeXRef
    _amigaguide_AddAmigaGuideHostA,          // -138 AddAmigaGuideHostA
    _amigaguide_RemoveAmigaGuideHostA,       // -144 RemoveAmigaGuideHostA
    _amigaguide_Reserved,                    // -150 OpenE (private)
    _amigaguide_Reserved,                    // -156 LockE (private)
    _amigaguide_Reserved,                    // -162 CopyPathList (private)
    _amigaguide_Reserved,                    // -168 AddPathEntries (private)
    _amigaguide_Reserved,                    // -174 FreePathList (private)
    _amigaguide_Reserved,                    // -180 ParsePathString (private)
    _amigaguide_Reserved,                    // -186 OpenDataBase (private)
    _amigaguide_Reserved,                    // -192 LoadNode (private)
    _amigaguide_Reserved,                    // -198 UnloadNode (private)
    _amigaguide_Reserved,                    // -204 CloseDataBase (private)
    _amigaguide_GetAmigaGuideString,         // -210 GetAmigaGuideString
    (APTR) ((LONG)-1)
};

struct MyDataInit __g_lxa_amigaguide_DataTab =
{
    /* ln_Type      */ INITBYTE(OFFSET(Node,         ln_Type),      NT_LIBRARY),
    /* ln_Name      */ 0x80, (UBYTE) (ULONG) OFFSET(Node,    ln_Name), (ULONG) &_g_amigaguide_ExLibName[0],
    /* lib_Flags    */ INITBYTE(OFFSET(Library,      lib_Flags),    LIBF_SUMUSED|LIBF_CHANGED),
    /* lib_Version  */ INITWORD(OFFSET(Library,      lib_Version),  VERSION),
    /* lib_Revision */ INITWORD(OFFSET(Library,      lib_Revision), REVISION),
    /* lib_IdString */ 0x80, (UBYTE) (ULONG) OFFSET(Library, lib_IdString), (ULONG) &_g_amigaguide_ExLibID[0],
    (ULONG) 0
};
