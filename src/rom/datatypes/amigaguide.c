/*
 * lxa - amigaguide.datatype: hypertext pages with links and a row of
 * buttons, for datatypesclass.
 *
 * Part of lxa. Licensed under the MIT License.
 *
 * One object is a whole guide: it reads the database, lays out the page it
 * shows, draws it with the buttons above it, and goes to other pages when a
 * link or a button is pressed, or by DTM_GOTO and DTM_TRIGGER.  Every new
 * page is loaded by the layout process; the program hears DTA_Busy and the
 * title "Loading..." first and DTA_Sync when the page can be drawn.  Links
 * to files that are no guides show them with an object of their class.
 * Behaviour: probes datatypes/guide*.  Deliberately different: 3.1 leaves
 * the last row of some pages out of DTA_TotalVert (it counts the line ends
 * of the source), and copies source text when a part of a page is marked;
 * lxa counts the rows and copies what the page shows.
 */
#include <datatypes/textclass.h>
#include <devices/inputevent.h>
#include <graphics/gfxbase.h>
#include <graphics/gfxmacros.h>
#include <libraries/iffparse.h>
#include <dos/dostags.h>
#include <clib/iffparse_protos.h>
#include <clib/dos_protos.h>
#include <clib/datatypes_protos.h>
#include <clib/diskfont_protos.h>
#include <clib/amigaguide_protos.h>
#include <inline/iffparse.h>
#include <inline/dos.h>
#include <inline/datatypes.h>
#include <inline/diskfont.h>
#include <inline/amigaguide.h>

#include "../gadgets/classlib.h"
#include "dtpriv.h"
#include "guidepriv.h"

#define NAMELEN  256
#define MAXTABS  16

enum { WRAP_NONE, WRAP_WORD, WRAP_SMART };
enum { J_LEFT, J_CENTER, J_RIGHT };
enum { B_CONTENTS, B_INDEX, B_HELP, B_RETRACE, B_PREV, B_NEXT, B_COUNT };

/* a piece of the source, not terminated */
struct Str
{
    const UBYTE *s;
    LONG         n;
};

struct GuideNode
{
    struct GuideNode *next;
    struct GuideFile *file;
    struct Str        name, title, toc, prev, succ, font, onopen, onclose;
    struct Str        text;
    LONG              fontsize, tab;
    WORD              wrap;
    /* of a host */
    struct opNodeIO   io;
    UBYTE            *buf;              /* the file it named */
    UBYTE             strings[1];
};

/* a database, or a file that is none (nodes NULL) */
struct GuideFile
{
    struct GuideFile *next;
    UBYTE            *buf;
    LONG              len;
    struct GuideNode *nodes;
    struct Str        index, help, font, onopen, onclose;
    LONG              fontsize, tab;
    WORD              wrap;
    struct GuideHost *host;             /* the pages come from a program */
    BOOL              running;          /* @onclose is due */
    UBYTE             name[NAMELEN];
};

/* what is drawn with one font style and one pair of pens */
struct Seg
{
    struct Seg *next;
    LONG        row, x, w;
    STRPTR      text;
    LONG        len;
    UBYTE       style, fg, bg;          /* fg, bg: index into DrawInfo's pens */
    BOOL        link, gap;
    struct Str  cmd;
};

struct Page
{
    struct Seg      *segs;
    struct Seg      *last;
    STRPTR           text;
    LONG             used;
    LONG             rows, width;
    struct TextFont *font;
};

struct Visit
{
    struct Visit     *next;
    struct GuideNode *node;             /* NULL: file */
    struct GuideFile *file;
    LONG              top, field;
};

/* what the layout process has to do */
enum { REQ_NONE, REQ_GOTO, REQ_RETRACE, REQ_RUN, REQ_REXX };

struct Guide
{
    struct GuideFile *files;
    struct GuideNode *node;             /* of the page; NULL: file->sub */
    struct GuideFile *file;
    struct Page       page;
    Object           *sub;              /* shows a file that is no guide */
    struct Visit     *past;
    LONG              field;            /* the selected link */
    LONG              visvert;
    struct TextAttr   attr;
    struct TextFont  *font;             /* of the buttons, and of pages without @FONT */
    UBYTE             first[64];        /* DTA_NodeName */
    struct GuideNode *opened;           /* a host's page */
    ULONG             group;
    const UBYTE      *port;             /* ARexx */
    BOOL              loaded;
    BOOL              drawn;            /* since the page is there */

    WORD              req;
    LONG              reqline;
    UBYTE             reqarg[NAMELEN];
    UBYTE             errname[NAMELEN];

    /* the mouse */
    WORD              button;           /* pressed button, -1 */
    struct Seg       *press;            /* pressed link */
    BOOL              inside;
    BOOL              marking, marked;
    LONG              mx0, my0, mx1, my1;       /* pixel and row */
    struct Rectangle  domain;
};

const char  classlib_LibName[]    = "amigaguide.datatype";
const char  classlib_LibID[]      = "amigaguide 40.1 (1.1.2027)\r\n";
const UWORD classlib_Version      = 40;
const UWORD classlib_Revision     = 1;
const char  classlib_SuperClass[] = DATATYPESCLASS;
const UWORD classlib_InstSize     = sizeof(struct Guide);

struct DosLibrary *DOSBase = NULL;
struct Library    *IFFParseBase = NULL;
struct Library    *DataTypesBase = NULL;
struct Library    *DiskfontBase = NULL;
struct Library    *AmigaGuideBase = NULL;
static struct GuideShared *shared;

static Class *guide_engine(register struct ClassLibBase *base __asm("a6"))
{
    return base->cb_Class;
}

APTR classlib_FuncTab[] =
{
    (APTR)classlib_Open,
    (APTR)classlib_Close,
    (APTR)classlib_Expunge,
    (APTR)classlib_ExtFunc,
    (APTR)guide_engine,
    (APTR)-1
};

BOOL classlib_Setup(void)
{
    DOSBase       = (struct DosLibrary *)OpenLibrary((STRPTR)"dos.library", 39);
    IFFParseBase  = OpenLibrary((STRPTR)"iffparse.library", 39);
    DataTypesBase = OpenLibrary((STRPTR)"datatypes.library", 39);
    DiskfontBase  = OpenLibrary((STRPTR)"diskfont.library", 36);
    if ((AmigaGuideBase = OpenLibrary((STRPTR)"amigaguide.library", 39)))
        GetAmigaGuideAttr(LXA_AGA_Shared, NULL, (ULONG *)&shared);
    return DOSBase && IFFParseBase && DataTypesBase;
}

void classlib_Cleanup(void)
{
    if (AmigaGuideBase) CloseLibrary(AmigaGuideBase);
    if (DiskfontBase)  CloseLibrary(DiskfontBase);
    if (DataTypesBase) CloseLibrary(DataTypesBase);
    if (IFFParseBase)  CloseLibrary(IFFParseBase);
    if (DOSBase)       CloseLibrary((struct Library *)DOSBase);
    DiskfontBase = DataTypesBase = IFFParseBase = NULL;
    DOSBase = NULL;
}

static ULONG guide_methods[] =
{
    OM_NEW, OM_GET, OM_SET, OM_UPDATE, OM_DISPOSE, GM_LAYOUT, GM_HITTEST, GM_GOACTIVE, GM_HANDLEINPUT, GM_RENDER,
    DTM_CLEARSELECTED, DTM_PRINT, DTM_COPY, DTM_WRITE, DTM_GOTO, DTM_TRIGGER, DTM_REMOVEDTOBJECT, DTM_FRAMEBOX, ~0UL
};

static struct DTMethod guide_triggers[] =
{
    { (STRPTR)"Contents", (STRPTR)"CONTENTS", STM_CONTENTS },
    { (STRPTR)"Index",    (STRPTR)"INDEX",    STM_INDEX },
    { (STRPTR)"Retrace",  (STRPTR)"RETRACE",  STM_RETRACE },
    { (STRPTR)"Browse <", (STRPTR)"PREVIOUS", STM_BROWSE_PREV },
    { (STRPTR)"Browse >", (STRPTR)"NEXT",     STM_BROWSE_NEXT },
    { NULL, NULL, 0 }
};

static const char * const button_names[B_COUNT] = { "Contents", "Index", "Help", "Retrace", "Browse <", "Browse >" };

static struct DTSpecialInfo *special(Object *o)
{
    return (struct DTSpecialInfo *)((struct Gadget *)o)->SpecialInfo;
}

/* ---- strings ------------------------------------------------------------- */

static UBYTE lower(UBYTE c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

static BOOL is_space(UBYTE c)
{
    return c == ' ' || c == '\t';
}

static LONG length(const UBYTE *s)
{
    LONG n = 0;
    while (s[n])
        n++;
    return n;
}

static BOOL same(const struct Str *a, const UBYTE *s, LONG n)
{
    LONG i;
    if (a->n != n)
        return FALSE;
    for (i = 0; i < n; i++)
        if (lower(a->s[i]) != lower(s[i]))
            return FALSE;
    return TRUE;
}

static BOOL is(const struct Str *a, const char *s)
{
    return same(a, (const UBYTE *)s, length((const UBYTE *)s));
}

static void copy_str(UBYTE *to, LONG max, const UBYTE *s, LONG n)
{
    LONG i;
    for (i = 0; i < n && i < max - 1; i++)
        to[i] = s[i];
    to[i] = 0;
}

static LONG number(const struct Str *a)
{
    LONG i = 0, v = 0;
    BOOL neg = FALSE;
    if (a->n && (a->s[0] == '-' || a->s[0] == '+'))
        neg = a->s[i++] == '-';
    for (; i < a->n && a->s[i] >= '0' && a->s[i] <= '9'; i++)
        v = v * 10 + a->s[i] - '0';
    return neg ? -v : v;
}

/* the next word of r, or what stands in quotes; FALSE: none left */
static BOOL word(struct Str *r, struct Str *w)
{
    while (r->n && is_space(*r->s))
        r->s++, r->n--;
    w->s = r->s;
    w->n = 0;
    if (!r->n)
        return FALSE;
    if (*r->s == '"')
    {
        r->s++, r->n--;
        w->s = r->s;
        while (r->n && *r->s != '"')
            r->s++, r->n--, w->n++;
        if (r->n)
            r->s++, r->n--;
        return TRUE;
    }
    while (r->n && !is_space(*r->s))
        r->s++, r->n--, w->n++;
    return TRUE;
}

/* ---- the database -------------------------------------------------------- */

/* commands that mean the same for a file and for a node (@INDEX and @HELP
 * in a node are for the whole file, the last one counts: probe guidepages) */
static void common_command(const struct Str *c, struct Str a, struct Str *font, LONG *fontsize, LONG *tab, WORD *wrap,
                           struct Str *index, struct Str *help, struct Str *onopen, struct Str *onclose)
{
    struct Str w;

    if (is(c, "wordwrap"))       *wrap = WRAP_WORD;
    else if (is(c, "smartwrap")) *wrap = WRAP_SMART;
    else if (is(c, "index"))     word(&a, index);
    else if (is(c, "help"))      word(&a, help);
    else if (is(c, "onopen"))    word(&a, onopen);
    else if (is(c, "onclose"))   word(&a, onclose);
    else if (is(c, "tab"))
    {
        if (word(&a, &w) && number(&w) > 0)
            *tab = number(&w);
    }
    else if (is(c, "font"))
    {
        if (word(&a, font) && word(&a, &w))
            *fontsize = number(&w);
    }
}

static struct GuideFile *parse(struct GuideFile *f)
{
    const UBYTE *s = f->buf, *end = f->buf + f->len;
    struct GuideNode *n = NULL, *last = NULL;

    while (s < end)
    {
        const UBYTE *e = s;
        while (e < end && *e != '\n')
            e++;
        if (*s == '@' && e - s > 1 && s[1] != '{')
        {
            struct Str l = { s + 1, e - s - 1 }, c;
            if (l.n && l.s[l.n - 1] == '\r')
                l.n--;
            word(&l, &c);
            if (!n)
            {
                if (is(&c, "node"))
                {
                    if (!(n = AllocVec(sizeof(*n), MEMF_PUBLIC | MEMF_CLEAR)))
                        break;
                    word(&l, &n->name);
                    if (!word(&l, &n->title))
                        n->title = n->name;
                    n->file     = f;
                    n->wrap     = f->wrap;
                    n->font     = f->font;
                    n->fontsize = f->fontsize;
                    n->tab      = f->tab;
                    n->text.s   = e < end ? e + 1 : e;
                    if (last)
                        last->next = n;
                    else
                        f->nodes = n;
                    last = n;
                }
                else
                    common_command(&c, l, &f->font, &f->fontsize, &f->tab, &f->wrap, &f->index, &f->help, &f->onopen, &f->onclose);
            }
            else if (is(&c, "endnode"))
            {
                n->text.n = s - n->text.s;
                n = NULL;
            }
            else if (is(&c, "title"))  word(&l, &n->title);
            else if (is(&c, "toc"))    word(&l, &n->toc);
            else if (is(&c, "next"))   word(&l, &n->succ);
            else if (is(&c, "prev"))   word(&l, &n->prev);
            else
                common_command(&c, l, &n->font, &n->fontsize, &n->tab, &n->wrap, &f->index, &f->help, &n->onopen, &n->onclose);
        }
        s = e + 1;
    }
    if (n)
        n->text.n = end - n->text.s;
    return f;
}

/* @onopen and @onclose: the program gets the file and the node */
static void script(const struct Str *program, struct GuideFile *f, struct GuideNode *n)
{
    UBYTE line[NAMELEN * 2];

    if (!shared || !program->n || f->host)
        return;
    copy_str(line, sizeof(line), program->s, program->n);
    copy_str(line + length(line), 2, (const UBYTE *)" ", 1);
    copy_str(line + length(line), sizeof(line) - length(line), f->name, length(f->name));
    if (n)
    {
        copy_str(line + length(line), 2, (const UBYTE *)" ", 1);
        copy_str(line + length(line), sizeof(line) - length(line), n->name.s, n->name.n);
    }
    shared->rexx(line, FALSE, NULL);
}

static void file_opened(struct GuideFile *f)
{
    script(&f->onopen, f, NULL);
    f->running = TRUE;
}

static void free_file(struct GuideFile *f)
{
    struct GuideNode *n, *x;

    if (f->running)
        script(&f->onclose, f, NULL);
    for (n = f->nodes; n; n = x)
    {
        x = n->next;
        FreeVec(n);
    }
    if (f->buf)
        FreeVec(f->buf);
    if (f->host)
        f->host->host.agh_UseCnt--;
    FreeVec(f);
}

/* the open file; a database is parsed, any other file is only noted */
static struct GuideFile *read_file(BPTR fh)
{
    static const char mark[] = "@database";
    struct GuideFile *f = AllocVec(sizeof(*f), MEMF_PUBLIC | MEMF_CLEAR);
    LONG i, size;

    if (!f)
        return NULL;
    NameFromFH(fh, f->name, NAMELEN);
    Seek(fh, 0, OFFSET_END);
    size = Seek(fh, 0, OFFSET_BEGINNING);
    if (size < 0 || !(f->buf = AllocVec(size + 1, MEMF_PUBLIC)) || (f->len = Read(fh, f->buf, size)) < 0)
    {
        free_file(f);
        return NULL;
    }
    f->buf[f->len] = 0;
    for (i = 0; i < 9 && i < f->len && lower(f->buf[i]) == mark[i]; i++)
        ;
    if (i == 9)
        return parse(f);
    FreeVec(f->buf);
    f->buf = NULL;
    f->len = 0;
    return f;
}

static struct GuideNode *find_node(struct GuideFile *f, const UBYTE *s, LONG len)
{
    struct GuideNode *n;
    for (n = f->nodes; n; n = n->next)
        if (same(&n->name, s, len))
            return n;
    return NULL;
}

static BPTR try_open(const UBYTE *dir, const UBYTE *name)
{
    UBYTE path[NAMELEN];
    BPTR lock, fh;

    copy_str(path, NAMELEN, dir, length(dir));
    if (!AddPart(path, (STRPTR)name, NAMELEN) || !(lock = Lock(path, ACCESS_READ)))
        return 0;
    if (!(fh = OpenFromLock(lock)))
        UnLock(lock);
    return fh;
}

/* ---- pages that programs supply ------------------------------------------ */

static ULONG call_host(struct GuideHost *h, APTR msg)
{
    return CallHookPkt(&h->host.agh_Dispatcher, h->node.ln_Name, msg);
}

/* the attributes the methods come with */
static struct TagItem *host_tags(struct Guide *g, struct GadgetInfo *gi, struct TagItem *t, struct Rectangle *r)
{
    tag(&t[0], HTNA_HelpGroup, g->group);
    tag(&t[1], TAG_DONE, 0);
    if (gi)
    {
        r->MinX = gi->gi_Domain.Left;
        r->MinY = gi->gi_Domain.Top;
        r->MaxX = r->MinX + gi->gi_Domain.Width - 1;
        r->MaxY = r->MinY + gi->gi_Domain.Height - 1;
        tag(&t[1], HTNA_Screen, (ULONG)gi->gi_Screen);
        tag(&t[2], HTNA_Rectangle, (ULONG)r);
        tag(&t[3], TAG_DONE, 0);
    }
    return t;
}

/* does one of them know the page?  The answer is kept as a node of a file
 * that stands for the host */
static struct GuideNode *ask_hosts(struct Guide *g, struct GadgetInfo *gi, const UBYTE *name)
{
    struct GuideNode *n = NULL;
    struct GuideHost *h;

    if (!shared)
        return NULL;
    ObtainSemaphoreShared(&shared->lock);
    for (h = (struct GuideHost *)shared->hosts.lh_Head; h->node.ln_Succ && !n; h = (struct GuideHost *)h->node.ln_Succ)
    {
        struct TagItem t[4];
        struct Rectangle r;
        struct opFindHost m;
        struct GuideFile *f;
        struct Str *to[5];
        STRPTR from[5];
        UBYTE *s;
        LONG i, len;

        m.MethodID  = HM_FINDNODE;
        m.ofh_Attrs = host_tags(g, gi, t, &r);
        m.ofh_Node  = m.ofh_Title = (STRPTR)name;
        m.ofh_TOC   = m.ofh_Next = m.ofh_Prev = NULL;
        if (!call_host(h, &m))
            continue;
        for (f = g->files; f && f->host != h; f = f->next)
            ;
        if (!f)
        {
            if (!(f = AllocVec(sizeof(*f), MEMF_PUBLIC | MEMF_CLEAR)))
                break;
            copy_str(f->name, NAMELEN, (UBYTE *)h->node.ln_Name, length((UBYTE *)h->node.ln_Name));
            f->host = h;
            h->host.agh_UseCnt++;
            f->next = g->files;
            g->files = f;
        }
        from[0] = (STRPTR)name; from[1] = m.ofh_Title; from[2] = m.ofh_TOC; from[3] = m.ofh_Next; from[4] = m.ofh_Prev;
        for (len = i = 0; i < 5; i++)
            len += from[i] ? length(from[i]) + 1 : 0;
        if (!(n = AllocVec(sizeof(*n) + len, MEMF_PUBLIC | MEMF_CLEAR)))
            break;
        to[0] = &n->name; to[1] = &n->title; to[2] = &n->toc; to[3] = &n->succ; to[4] = &n->prev;
        for (s = n->strings, i = 0; i < 5; i++)
            if (from[i])
            {
                to[i]->s = s;
                to[i]->n = length(from[i]);
                copy_str(s, to[i]->n + 1, from[i], to[i]->n);
                s += to[i]->n + 1;
            }
        n->file = f;
        n->next = f->nodes;
        f->nodes = n;
    }
    ReleaseSemaphore(&shared->lock);
    return n;
}

static void close_host_node(struct Guide *g)
{
    struct GuideNode *n = g->opened;
    struct TagItem t[4];

    if (!n)
        return;
    n->io.MethodID  = HM_CLOSENODE;
    n->io.onm_Flags = 0;
    n->io.onm_Attrs = host_tags(g, NULL, t, NULL);
    call_host(n->file->host, &n->io);
    n->file->host->host.agh_UseCnt--;
    if (n->buf)
        FreeVec(n->buf);
    n->buf = NULL;
    n->text.n = 0;
    g->opened = NULL;
}

static void open_host_node(struct Guide *g, struct GuideNode *n, struct GadgetInfo *gi)
{
    struct TagItem t[4];
    struct Rectangle r;
    BPTR fh;

    n->io.MethodID      = HM_OPENNODE;
    n->io.onm_Attrs     = host_tags(g, gi, t, &r);
    n->io.onm_Node      = (STRPTR)n->name.s;
    n->io.onm_FileName  = n->io.onm_DocBuffer = NULL;
    n->io.onm_BuffLen   = n->io.onm_Flags = 0;
    n->text.n = 0;
    if (!call_host(n->file->host, &n->io))
        return;
    n->file->host->host.agh_UseCnt++;
    g->opened = n;
    if (n->io.onm_DocBuffer)
    {
        n->text.s = n->io.onm_DocBuffer;
        n->text.n = n->io.onm_BuffLen;
    }
    else if (n->io.onm_FileName && (fh = Open(n->io.onm_FileName, MODE_OLDFILE)))
    {
        LONG size;
        Seek(fh, 0, OFFSET_END);
        size = Seek(fh, 0, OFFSET_BEGINNING);
        if (size > 0 && (n->buf = AllocVec(size, MEMF_PUBLIC)))
        {
            n->text.s = n->buf;
            n->text.n = Read(fh, n->buf, size);
            if (n->text.n < 0)
                n->text.n = 0;
        }
        Close(fh);
    }
}

/* a guide named in a link: beside the present one, then in the drawers of
 * ENV:AmigaGuide/Path, then in HELP: */
static struct GuideFile *get_file(struct Guide *g, const UBYTE *name)
{
    struct GuideFile *f;
    UBYTE dir[NAMELEN], full[NAMELEN];
    BPTR fh;

    copy_str(dir, NAMELEN, g->file->name, length(g->file->name));
    *PathPart(dir) = 0;
    if (!(fh = try_open(dir, name)))
    {
        UBYTE path[NAMELEN];
        LONG i, k, n = GetVar((STRPTR)"AmigaGuide/Path", path, NAMELEN, GVF_GLOBAL_ONLY);
        for (i = 0; i < n && !fh; i = k + 1)
        {
            while (i < n && is_space(path[i]))
                i++;
            for (k = i; k < n && !is_space(path[k]) && path[k] != '\n'; k++)
                ;
            copy_str(dir, NAMELEN, path + i, k - i);
            if (k > i)
                fh = try_open(dir, name);
        }
        if (!fh)
            fh = try_open((const UBYTE *)"HELP:", name);
    }
    if (!fh)
    {
        SetIoErr(DTERROR_COULDNT_OPEN);
        return NULL;
    }
    NameFromFH(fh, full, NAMELEN);
    for (f = g->files; f; f = f->next)
    {
        struct Str a = { f->name, length(f->name) };
        if (same(&a, full, length(full)))
            break;
    }
    if (!f && (f = read_file(fh)))
    {
        f->next = g->files;
        g->files = f;
        file_opened(f);
    }
    Close(fh);
    if (!f)
        SetIoErr(ERROR_NO_FREE_STORE);
    return f;
}

/* ---- the layout of a page ------------------------------------------------ */

struct Layout
{
    struct Page    *p;
    struct RastPort rp;
    LONG            limit;              /* width of the page; wrap */
    WORD            wrap, just;
    LONG            space, tab;
    LONG            tabs[MAXTABS], ntabs;
    LONG            lindent, pari;
    UBYTE           style, fg, bg;
    LONG            row, x;
    BOOL            first;              /* first row of a paragraph */
    BOOL            empty;              /* nothing on this row yet */
    struct Seg     *rowseg;             /* its first piece */
    struct Seg     *wordseg;            /* the piece where the last word began */
    LONG            wordpos, wordx;     /* and where in it */
    BOOL            joining;            /* this space stands for a line end */
    BOOL            wordjoin;           /* the last space does */
    BOOL            gap;                /* the next piece does not go on with the last */
    BOOL            nomem;
};

static LONG indent(struct Layout *l)
{
    LONG n = l->lindent + (l->first ? l->pari : 0);
    return n > 0 ? n * l->space : 0;
}

static LONG text_width(struct Layout *l, STRPTR s, LONG n)
{
    return n > 0 ? (UWORD)TextLength(&l->rp, s, n) : 0;
}

static struct Seg *new_seg(struct Layout *l)
{
    struct Seg *s = AllocVec(sizeof(*s), MEMF_PUBLIC | MEMF_CLEAR);
    if (!s)
    {
        l->nomem = TRUE;
        return NULL;
    }
    s->row   = l->row;
    s->x     = l->x;
    s->text  = l->p->text + l->p->used;
    s->style = l->style;
    s->fg    = l->fg;
    s->bg    = l->bg;
    if (l->p->last)
        l->p->last->next = s;
    else
        l->p->segs = s;
    l->p->last = s;
    if (!l->rowseg)
        l->rowseg = s;
    return s;
}

static void end_row(struct Layout *l)
{
    LONG shift = 0;
    struct Seg *s;

    if (l->x > l->p->width)
        l->p->width = l->x;
    if (l->just == J_CENTER)
        shift = (l->limit - l->x) / 2;
    else if (l->just == J_RIGHT)
        shift = l->limit - l->x;
    if (shift > 0)
        for (s = l->rowseg; s; s = s->next)
            s->x += shift;
    l->row++;
    l->rowseg = l->wordseg = NULL;
    l->empty = TRUE;
}

static void begin_row(struct Layout *l, BOOL first)
{
    l->first = first;
    l->x = indent(l);
}

/* the row is too long: what stands behind its last space goes to the next
 * one.  FALSE: there is no space */
static BOOL break_row(struct Layout *l)
{
    struct Seg *s = l->wordseg, *moved, *m;
    LONG pos = l->wordpos, x = l->wordx, cut;
    BOOL next;

    if (!s)
        return FALSE;
    next = pos >= s->len && s->next;
    if (pos >= s->len)
        moved = s->next;
    else
    {
        if (!(moved = AllocVec(sizeof(*moved), MEMF_PUBLIC)))
        {
            l->nomem = TRUE;
            return FALSE;
        }
        *moved = *s;
        moved->text += pos;
        moved->len  -= pos;
        moved->w    -= x - s->x;
        moved->x     = x;
        s->next = moved;
        if (l->p->last == s)
            l->p->last = moved;
    }
    /* the space itself is not shown at the end of the row */
    cut = l->x;
    if (pos <= s->len && pos > 0 && s->text[pos - 1] == ' ' && !s->link)
    {
        s->len = pos - 1;
        s->w = x - l->space - s->x;
        /* it counts for the width when it stands for a line end or when
         * another piece follows, as on 3.1 */
        l->x = l->wordjoin || next ? x : x - l->space;
    }
    else
        l->x = x;
    end_row(l);
    begin_row(l, FALSE);
    x = l->x - x;                       /* how far the rest moves */
    for (m = moved; m; m = m->next)
    {
        m->row = l->row;
        m->x += x;
    }
    l->x = cut + x;
    l->rowseg = moved;
    l->empty = moved == NULL;
    return TRUE;
}

static void put_char(struct Layout *l, UBYTE c)
{
    struct Seg *s = l->p->last;
    LONG w;

    if (l->nomem)
        return;
    if (!s || s->row != l->row || s->link || s->style != l->style || s->fg != l->fg || s->bg != l->bg ||
        l->gap || s->x + s->w != l->x || s->text + s->len != l->p->text + l->p->used)
        if (!(s = new_seg(l)))
            return;
    l->gap = FALSE;
    l->p->text[l->p->used++] = c;
    w = text_width(l, l->p->text + l->p->used - 1, 1);
    s->len++;
    s->w += w;
    l->x += w;
    l->empty = FALSE;
    /* a word must fit with the space behind it, but for the last of a line */
    if (l->wrap != WRAP_NONE && l->x > l->limit && !l->joining)
        break_row(l);
    if (c == ' ')
    {
        s = l->p->last;
        l->wordseg = s;
        l->wordpos = s->len;
        l->wordx = l->x;
        l->wordjoin = l->joining;
    }
}

static void put_tab(struct Layout *l)
{
    struct Seg *s;
    LONG i, to = 0;
    for (i = 0; i < l->ntabs && !to; i++)
        if (l->tabs[i] * l->space > l->x)
            to = l->tabs[i] * l->space;
    if (!to)
    {
        /* behind the last stop that was set they go on from there */
        LONG from = l->ntabs ? l->tabs[l->ntabs - 1] * l->space : 0, step = l->tab * l->space;
        to = from + ((l->x - from) / step + 1) * step;
    }
    l->x = to;
    if ((s = l->p->last) && s->row == l->row)
    {
        l->wordseg = s;
        l->wordpos = s->len;
        l->wordx = to;
        l->wordjoin = FALSE;
    }
    l->empty = FALSE;
}

static void new_line(struct Layout *l, BOOL paragraph)
{
    end_row(l);
    begin_row(l, paragraph);
}

static void set_style(struct Layout *l, UBYTE style)
{
    l->style = style;
    SetSoftStyle(&l->rp, style, 0xff);
}

static void put_link(struct Layout *l, const struct Str *label, const struct Str *cmd)
{
    struct Seg *s;
    LONG i, w;
    UBYTE style = l->style, fg = l->fg, bg = l->bg;

    set_style(l, FS_NORMAL);            /* links are always plain */
    l->fg = TEXTPEN;
    l->bg = BACKGROUNDPEN;
    if ((s = new_seg(l)))
    {
        for (i = 0; i < label->n; i++)
        {
            if (label->s[i] == '\\' && i + 1 < label->n)
                i++;
            l->p->text[l->p->used++] = label->s[i];
            s->len++;
        }
        w = text_width(l, s->text, s->len);
        s->link = TRUE;
        s->cmd  = *cmd;
        s->w = w + 4;
        l->x += s->w;
        if (l->wrap != WRAP_NONE && l->x > l->limit && !l->empty)
            break_row(l);
        l->empty = FALSE;
    }
    set_style(l, style);
    l->fg = fg;
    l->bg = bg;
}

static UBYTE pen_named(const struct Str *w, UBYTE def)
{
    static const struct { const char *name; UBYTE pen; } pens[] =
    {
        { "text", TEXTPEN }, { "shine", SHINEPEN }, { "shadow", SHADOWPEN }, { "fill", FILLPEN }, { "filltext", FILLTEXTPEN },
        { "background", BACKGROUNDPEN }, { "back", BACKGROUNDPEN }, { "highlight", HIGHLIGHTTEXTPEN }
    };
    LONG i;
    for (i = 0; i < (LONG)(sizeof(pens) / sizeof(pens[0])); i++)
        if (is(w, pens[i].name))
            return pens[i].pen;
    return def;
}

/* @{...} */
static void command(struct Layout *l, struct Str c)
{
    struct Str w, a = c;

    if (c.n && *c.s == '"')
    {
        word(&a, &w);
        while (a.n && is_space(*a.s))
            a.s++, a.n--;
        if (a.n)
            put_link(l, &w, &a);
        return;
    }
    if (!word(&a, &w))
        return;
    if (is(&w, "b"))             set_style(l, l->style | FSF_BOLD);
    else if (is(&w, "ub"))       set_style(l, l->style & ~FSF_BOLD);
    else if (is(&w, "i"))        set_style(l, l->style | FSF_ITALIC);
    else if (is(&w, "ui"))       set_style(l, l->style & ~FSF_ITALIC);
    else if (is(&w, "u"))        set_style(l, l->style | FSF_UNDERLINED);
    else if (is(&w, "uu"))       set_style(l, l->style & ~FSF_UNDERLINED);
    else if (is(&w, "plain"))    set_style(l, FS_NORMAL);
    else if (is(&w, "fg"))       { word(&a, &w); l->fg = pen_named(&w, l->fg); }
    else if (is(&w, "bg"))       { word(&a, &w); l->bg = pen_named(&w, l->bg); }
    else if (is(&w, "line"))     new_line(l, FALSE);
    else if (is(&w, "par"))      new_line(l, TRUE);
    else if (is(&w, "tab"))      put_tab(l);
    else if (is(&w, "jleft"))    l->just = J_LEFT;
    else if (is(&w, "jcenter"))  l->just = J_CENTER;
    else if (is(&w, "jright"))   l->just = J_RIGHT;
    else if (is(&w, "code"))     l->wrap = WRAP_NONE;
    else if (is(&w, "body"))     l->wrap = WRAP_WORD;
    else if (is(&w, "cleartabs")) l->ntabs = 0;
    else if (is(&w, "settabs"))
    {
        for (l->ntabs = 0; l->ntabs < MAXTABS && word(&a, &w); )
            l->tabs[l->ntabs++] = number(&w);
    }
    else if (is(&w, "lindent") || is(&w, "pari"))
    {
        LONG *v = is(&w, "pari") ? &l->pari : &l->lindent;
        *v = word(&a, &w) ? number(&w) : 0;
        if (l->empty)
            l->x = indent(l);
    }
    else if (is(&w, "pard"))
    {
        set_style(l, FS_NORMAL);
        l->fg = TEXTPEN;
        l->bg = BACKGROUNDPEN;
        l->lindent = l->pari = 0;
        l->just = J_LEFT;
        if (l->empty)
            l->x = 0;
    }
    else if (is(&w, "amigaguide"))
    {
        static const char name[] = "AmigaGuide\256";
        UBYTE style = l->style;
        LONG i;
        set_style(l, style | FSF_BOLD);
        for (i = 0; name[i]; i++)
            put_char(l, name[i]);
        set_style(l, style);
        /* the name takes the room its slant would need */
        if (!l->nomem && l->p->last)
        {
            l->p->last->gap = TRUE;
            l->p->last->w += 3;
            l->x += 3;
            l->gap = TRUE;
        }
    }
}

static struct TextFont *open_font(struct TextAttr *ta)
{
    struct TextFont *f = OpenFont(ta), *d;

    if ((!f || f->tf_YSize != ta->ta_YSize) && DiskfontBase && (d = OpenDiskFont(ta)))
    {
        if (f)
            CloseFont(f);
        f = d;
    }
    return f;
}

static void free_page(struct Page *p)
{
    struct Seg *s, *n;
    for (s = p->segs; s; s = n)
    {
        n = s->next;
        FreeVec(s);
    }
    if (p->text)
        FreeVec(p->text);
    if (p->font)
        CloseFont(p->font);
    p->segs = p->last = NULL;
    p->text = NULL;
    p->font = NULL;
    p->used = p->rows = p->width = 0;
}

/* room for the text: @{amigaguide} is the only command that shows more
 * than it takes */
static BOOL make_page(struct Guide *g, struct GuideNode *n, struct Page *p, LONG width)
{
    const UBYTE *s = n->text.s, *end = s + n->text.n;
    struct Layout *l;
    BOOL ok;

    p->segs = p->last = NULL;
    p->font = NULL;
    p->used = p->rows = p->width = 0;
    if (!(l = AllocVec(sizeof(*l), MEMF_PUBLIC | MEMF_CLEAR)))
        return FALSE;
    if (!(p->text = AllocVec(n->text.n + 1, MEMF_PUBLIC)))
    {
        FreeVec(l);
        return FALSE;
    }
    if (n->font.n && n->fontsize > 0)
    {
        UBYTE name[64];
        struct TextAttr ta;
        copy_str(name, sizeof(name) - 6, n->font.s, n->font.n);
        if (n->font.n < 5 || lower(name[n->font.n - 1]) != 't' || name[n->font.n - 5] != '.')
        {
            LONG k = length(name), i;
            for (i = 0; i < 6; i++)
                name[k + i] = ".font"[i];
        }
        ta.ta_Name  = name;
        ta.ta_YSize = n->fontsize;
        ta.ta_Style = FS_NORMAL;
        ta.ta_Flags = 0;
        p->font = open_font(&ta);
    }
    InitRastPort(&l->rp);
    SetFont(&l->rp, p->font ? p->font : g->font);
    l->p     = p;
    l->limit = width;
    l->wrap  = n->wrap;
    l->space = text_width(l, (STRPTR)" ", 1);
    if (l->space < 1)
        l->space = 1;
    l->tab   = n->tab > 0 ? n->tab : 8;
    l->fg    = TEXTPEN;
    l->bg    = BACKGROUNDPEN;
    l->empty = l->first = TRUE;

    while (s < end && !l->nomem)
    {
        const UBYTE *e;

        /* a line that begins with a command of the node shows nothing */
        if (*s == '@' && (s == n->text.s || s[-1] == '\n') && (s + 1 >= end || s[1] != '{'))
        {
            while (s < end && *s != '\n')
                s++;
            s++;
            continue;
        }
        if (*s == '@' && s + 1 < end && s[1] == '{')
        {
            struct Str c = { s + 2, 0 };
            BOOL quote = FALSE;
            for (e = s + 2; e < end && *e != '\n' && (quote || *e != '}'); e++)
                if (*e == '"')
                    quote = !quote;
            c.n = e - c.s;
            if (c.n && c.s[c.n - 1] == '\r')
                c.n--;
            command(l, c);
            s = e + 1;                  /* an unfinished one takes the line's end along */
            continue;
        }
        if (*s == '\\' && s + 1 < end && s[1] != '\n')
        {
            put_char(l, s[1]);
            s += 2;
            continue;
        }
        if (*s == '\n')
        {
            s++;
            if (l->wrap == WRAP_SMART && s < end)
            {
                l->joining = TRUE;
                put_char(l, ' ');
                l->joining = FALSE;
                for (; s < end && *s == '\n'; s++)
                    new_line(l, FALSE);
            }
            else
                new_line(l, FALSE);
            continue;
        }
        if (*s == '\t')
            put_tab(l);
        else if (*s != '\r')
            put_char(l, *s);
        s++;
    }
    if (!l->empty)
        end_row(l);
    p->rows = l->row;
    ok = !l->nomem;
    if (!ok)
        free_page(p);
    FreeVec(l);
    return ok;
}

/* ---- where things are ---------------------------------------------------- */

static struct TextFont *page_font(struct Guide *g)
{
    return g->page.font ? g->page.font : g->font;
}

struct Geometry
{
    struct IBox b;              /* all of it */
    LONG        bw, bh;         /* a button */
    LONG        cols, rows;     /* of buttons */
    LONG        top;            /* the page, from b.Top */
};

static BOOL geometry(struct Guide *g, Object *o, struct Geometry *m)
{
    struct IBox *b = (struct IBox *)get1(o, DTA_Domain);
    struct RastPort rp;
    LONG i;

    if (!b || !g->font)
        return FALSE;
    m->b = *b;
    InitRastPort(&rp);
    SetFont(&rp, g->font);
    for (i = m->bw = 0; i < B_COUNT; i++)
    {
        LONG w = (UWORD)TextLength(&rp, (STRPTR)button_names[i], length((const UBYTE *)button_names[i])) + 16;
        if (w > m->bw)
            m->bw = w;
    }
    m->bh = g->font->tf_YSize + 3;
    m->cols = (m->b.Width + 2) / (m->bw + 2);
    if (m->cols < 1)       m->cols = 1;
    if (m->cols > B_COUNT) m->cols = B_COUNT;
    m->rows = (B_COUNT + m->cols - 1) / m->cols;
    m->top = m->rows * (m->bh + 2) + 3;
    return TRUE;
}

/* the height 3.1 gives the page: it takes the object's place in the window
 * for the height of the first row of buttons (probe datatypes/guidesize) */
static LONG page_height(struct Geometry *m)
{
    LONG h = m->b.Height - m->b.Top - 3 - (m->rows - 1) * (m->bh + 2);
    return h > 0 ? h : 0;
}

static struct Seg *link_number(struct Guide *g, LONG n)
{
    struct Seg *s;
    for (s = g->page.segs; s; s = s->next)
        if (s->link && n-- == 0)
            return s;
    return NULL;
}

static LONG number_of(struct Guide *g, struct Seg *l)
{
    struct Seg *s;
    LONG n = 0;
    for (s = g->page.segs; s && s != l; s = s->next)
        if (s->link)
            n++;
    return s ? n : -1;
}

/* the page a button leads to */
static struct Str target(struct Guide *g, WORD button)
{
    struct Str none = { NULL, 0 };
    struct GuideNode *n = g->node, *p;

    if (!n)
        return none;
    switch (button)
    {
        case B_CONTENTS:
            if (n->toc.n)
                return n->toc;
            p = find_node(n->file, (const UBYTE *)"main", 4);
            return p && p != n ? p->name : none;
        case B_INDEX:
            return n->file->index;
        case B_HELP:
            return n->file->help;
        case B_PREV:
            if (n->prev.n)
                return n->prev;
            for (p = n->file->nodes; p && p->next != n; p = p->next)
                ;
            return p ? p->name : none;
        case B_NEXT:
            return n->succ.n ? n->succ : n->next ? n->next->name : none;
    }
    return none;
}

static BOOL enabled(struct Guide *g, WORD button)
{
    return button == B_RETRACE ? g->past != NULL : target(g, button).n > 0;
}

/* ---- drawing ------------------------------------------------------------- */

static const UWORD default_pens[NUMDRIPENS] = { 0, 1, 1, 2, 1, 3, 1, 0, 2, 1, 2, 1 };

static const UWORD *pens_of(struct GadgetInfo *gi)
{
    return gi && gi->gi_DrInfo ? gi->gi_DrInfo->dri_Pens : default_pens;
}

static void frame(struct RastPort *rp, const UWORD *pens, LONG x, LONG y, LONG w, LONG h, BOOL pressed)
{
    LONG r = x + w - 1, b = y + h - 1;

    SetAPen(rp, pens[pressed ? SHADOWPEN : SHINEPEN]);
    RectFill(rp, x, y, r - 1, y);
    RectFill(rp, x, y, x, b);
    RectFill(rp, x + 1, y, x + 1, b - 1);
    SetAPen(rp, pens[pressed ? SHINEPEN : SHADOWPEN]);
    RectFill(rp, r, y, r, b);
    RectFill(rp, x + 1, b, r, b);
    RectFill(rp, r - 1, y + 1, r - 1, b);
}

static void draw_button(struct Guide *g, struct Geometry *m, struct RastPort *rp, const UWORD *pens, WORD i, BOOL pressed)
{
    LONG x = m->b.Left + (i % m->cols) * (m->bw + 2), y = m->b.Top + (i / m->cols) * (m->bh + 2);
    const char *s = button_names[i];
    LONG n = length((const UBYTE *)s);

    SetFont(rp, g->font);
    SetSoftStyle(rp, FS_NORMAL, 0xff);
    SetDrMd(rp, JAM1);
    SetAPen(rp, pens[pressed ? FILLPEN : BACKGROUNDPEN]);
    RectFill(rp, x + 2, y + 1, x + m->bw - 3, y + m->bh - 2);
    SetAPen(rp, pens[pressed ? FILLTEXTPEN : TEXTPEN]);
    Move(rp, x + (m->bw - (UWORD)TextLength(rp, (STRPTR)s, n)) / 2, y + 2 + rp->TxBaseline);
    Text(rp, (STRPTR)s, n);
    frame(rp, pens, x, y, m->bw, m->bh, pressed);
    if (!enabled(g, i))
    {
        static const UWORD ghost[2] = { 0x4444, 0x1111 };
        SetAPen(rp, pens[SHADOWPEN]);
        SetAfPt(rp, (UWORD *)ghost, 1);
        RectFill(rp, x + 2, y + 1, x + m->bw - 3, y + m->bh - 2);
        SetAfPt(rp, NULL, 0);
    }
}

static void draw_header(struct Guide *g, struct Geometry *m, struct RastPort *rp, const UWORD *pens)
{
    LONG y = m->b.Top + m->top - 4, r = m->b.Left + m->b.Width - 1;
    WORD i;

    SetDrMd(rp, JAM1);
    SetAPen(rp, pens[BACKGROUNDPEN]);
    RectFill(rp, m->b.Left, m->b.Top, r, y - 1);
    RectFill(rp, m->b.Left, y + 2, r, y + 2);
    for (i = 0; i < B_COUNT; i++)
        draw_button(g, m, rp, pens, i, g->button == i && g->inside);
    SetAPen(rp, pens[SHINEPEN]);
    RectFill(rp, m->b.Left, y, r, y);
    SetAPen(rp, pens[SHADOWPEN]);
    RectFill(rp, m->b.Left, y + 1, r, y + 1);
}

/* the part of a character between left and right, by a bitmap of its own */
static __attribute__((noinline)) void part_char(struct RastPort *rp, struct TextFont *f, UBYTE c, LONG x, LONG y, LONG left, LONG right)
{
    LONG w = (WORD)TextLength(rp, (STRPTR)&c, 1), from = x < left ? left - x : 0, to = x + w > right ? right - x : w;
    struct BitMap *bm;
    struct RastPort tmp;

    if (w <= 0 || to <= from || !(bm = AllocBitMap(w + 16, f->tf_YSize, GetBitMapAttr(rp->BitMap, BMA_DEPTH), BMF_CLEAR, rp->BitMap)))
        return;
    InitRastPort(&tmp);
    tmp.BitMap = bm;
    SetFont(&tmp, f);
    SetSoftStyle(&tmp, rp->AlgoStyle, 0xff);
    SetDrMd(&tmp, JAM2);
    SetAPen(&tmp, rp->FgPen);
    SetBPen(&tmp, rp->BgPen);
    Move(&tmp, 0, f->tf_Baseline);
    Text(&tmp, (STRPTR)&c, 1);
    BltBitMapRastPort(bm, from, 0, rp, x + from, y, to - from, f->tf_YSize, 0xc0);
    WaitBlit();
    FreeBitMap(bm);
}

/* one piece of text, what fits between left and right */
static void draw_seg(struct Guide *g, struct Geometry *m, struct RastPort *rp, const UWORD *pens, struct Seg *s, LONG y, LONG left)
{
    struct TextFont *f = page_font(g);
    LONG x = m->b.Left + s->x - left, x1 = m->b.Left + m->b.Width, vu = f->tf_YSize + 2;
    STRPTR t = s->text;
    LONG n = s->len, fit;

    SetSoftStyle(rp, s->style, 0xff);
    if (s->link)
    {
        BOOL pressed = s == g->press && g->inside, sel = number_of(g, s) == g->field;
        if (x >= m->b.Left && x + s->w <= x1)
        {
            SetDrMd(rp, JAM1);
            SetAPen(rp, pens[sel ? FILLPEN : BACKGROUNDPEN]);
            if (s->w > 4)
                RectFill(rp, x + 2, y, x + s->w - 3, y + vu - 3);
            SetAPen(rp, pens[sel ? FILLTEXTPEN : TEXTPEN]);
            Move(rp, x + 2, y + f->tf_Baseline);
            Text(rp, t, n);
            frame(rp, pens, x, y - 1, s->w, vu, pressed);
            return;
        }
        x += 2;
    }
    SetDrMd(rp, JAM2);
    SetAPen(rp, pens[s->link && number_of(g, s) == g->field ? FILLTEXTPEN : s->fg]);
    SetBPen(rp, pens[s->link && number_of(g, s) == g->field ? FILLPEN : s->bg]);
    while (n && x < m->b.Left)
    {
        LONG w = (WORD)TextLength(rp, t, 1);
        if (x + w > m->b.Left)
            part_char(rp, f, *t, x, y, m->b.Left, x1);
        x += w;
        t++, n--;
    }
    /* (TextFit() needs more address registers than this GCC has left) */
    for (fit = n; fit && x + (LONG)(UWORD)TextLength(rp, t, fit) > x1; )
        fit--;
    if (fit < n && x < x1)
        part_char(rp, f, t[fit], x + (fit ? (LONG)(UWORD)TextLength(rp, t, fit) : 0), y, m->b.Left, x1);
    if (fit <= 0)
        return;
    Move(rp, x, y + f->tf_Baseline);
    Text(rp, t, fit);
    if (s->gap && rp->cp_x + 2 < x1)
    {
        SetAPen(rp, pens[s->bg]);
        RectFill(rp, rp->cp_x, y, rp->cp_x + 2, y + f->tf_YSize - 1);
    }
}

#define ALL_ROWS 0, 0x7fffffff

static __attribute__((noinline)) void draw_sub(struct Guide *g, struct RastPort *rp, struct GadgetInfo *gi)
{
    struct gpRender r;

    r.MethodID   = GM_RENDER;
    r.gpr_GInfo  = gi;
    r.gpr_RPort  = rp;
    r.gpr_Redraw = GREDRAW_REDRAW;
    CL_DoMethodA(g->sub, (Msg)&r);
}

static __attribute__((noinline)) void draw_rows(struct Guide *g, struct Geometry *m, struct RastPort *rp, const UWORD *pens,
                                                struct DTSpecialInfo *si, LONG row0, LONG row1)
{
    LONG vu = page_font(g)->tf_YSize + 2, top = si->si_TopVert, left = si->si_TopHoriz;
    LONG y = m->b.Top + m->top - 1 - top * vu;          /* of row 0 */
    LONG from, to = m->b.Top + m->b.Height - 1;
    struct Seg *s;

    if (row0 < top)
        row0 = top;
    from = y + row0 * vu;
    if (row1 >= top + si->si_VisVert)
        row1 = top + si->si_VisVert - 1;
    else
        to = y + (row1 + 1) * vu - 1;
    SetDrMd(rp, JAM1);
    SetAPen(rp, pens[BACKGROUNDPEN]);
    if (from <= to)
        RectFill(rp, m->b.Left, from, m->b.Left + m->b.Width - 1, to);
    SetFont(rp, page_font(g));
    for (s = g->page.segs; s; s = s->next)
        if (s->row >= row0 && s->row <= row1)
            draw_seg(g, m, rp, pens, s, y + s->row * vu + 1, left);
    SetSoftStyle(rp, FS_NORMAL, 0xff);
}

static void draw(struct Guide *g, Object *o, struct RastPort *rp, struct GadgetInfo *gi, LONG row0, LONG row1, BOOL header)
{
    const UWORD *pens = pens_of(gi);
    struct Geometry m;

    if (!rp || !geometry(g, o, &m) || m.b.Width <= 0 || m.b.Height <= 0 || !g->loaded)
        return;
    g->drawn = TRUE;
    if (header)
        draw_header(g, &m, rp, pens);
    if (g->sub)
        draw_sub(g, rp, gi);
    else
        draw_rows(g, &m, rp, pens, special(o), row0, row1);
    SetDrMd(rp, JAM2);
}

static void render(struct Guide *g, Object *o, struct RastPort *rp, struct GadgetInfo *gi, LONG row0, LONG row1, BOOL header)
{
    ObtainSemaphore(&special(o)->si_Lock);
    draw(g, o, rp, gi, row0, row1, header);
    ReleaseSemaphore(&special(o)->si_Lock);
}

static void redraw(struct Guide *g, Object *o, struct GadgetInfo *gi, LONG row0, LONG row1, BOOL header)
{
    struct RastPort *rp;

    if (gi && gi->gi_Window && (rp = ObtainGIRPort(gi)))
    {
        render(g, o, rp, gi, row0, row1, header);
        ReleaseGIRPort(rp);
    }
}

static void redraw_button(struct Guide *g, Object *o, struct GadgetInfo *gi, WORD i)
{
    struct Geometry m;
    struct RastPort *rp;

    if (gi && geometry(g, o, &m) && (rp = ObtainGIRPort(gi)))
    {
        draw_button(g, &m, rp, pens_of(gi), i, g->button == i && g->inside);
        SetDrMd(rp, JAM2);
        ReleaseGIRPort(rp);
    }
}

static void select_field(struct Guide *g, Object *o, struct GadgetInfo *gi, LONG n)
{
    struct Seg *a = link_number(g, g->field), *b = link_number(g, n);

    if (!b || a == b)
        return;
    g->field = n;
    if (a)
        redraw(g, o, gi, a->row, a->row, FALSE);
    redraw(g, o, gi, b->row, b->row, FALSE);
}

/* ---- going to a page ----------------------------------------------------- */

/* the layout process does the work */
static void request(struct Guide *g, Object *o, struct GadgetInfo *gi, WORD req, const UBYTE *arg, LONG n, LONG line)
{
    struct gpLayout l;
    struct TagItem t[4];

    copy_str(g->reqarg, NAMELEN, arg, n);
    g->reqline = line;
    g->req     = req;
    if (req == REQ_GOTO || req == REQ_RETRACE)
    {
        tag(&t[0], GA_ID, ((struct Gadget *)o)->GadgetID);
        tag(&t[1], DTA_Busy, TRUE);
        tag(&t[2], DTA_Title, (ULONG)"Loading...");
        tag(&t[3], TAG_DONE, 0);
        notify(o, gi, t);
    }
    l.MethodID    = GM_LAYOUT;
    l.gpl_GInfo   = gi;
    l.gpl_Initial = 0;
    DoAsyncLayout(o, &l);
}

/* a link's command */
static void run(struct Guide *g, Object *o, struct GadgetInfo *gi, struct Str c)
{
    struct Str w, a;

    if (!word(&c, &w))
        return;
    if (is(&w, "link") || is(&w, "alink"))
    {
        struct Str line;
        if (word(&c, &a))
            request(g, o, gi, REQ_GOTO, a.s, a.n, word(&c, &line) ? number(&line) : 0);
    }
    else if (is(&w, "system"))
    {
        if (word(&c, &a))
            request(g, o, gi, REQ_RUN, a.s, a.n, 0);
    }
    else if (is(&w, "rx") || is(&w, "rxs"))
    {
        if (word(&c, &a))
            request(g, o, gi, REQ_REXX, a.s, a.n, is(&w, "rxs"));
    }
    else if (is(&w, "close") || is(&w, "quit"))
    {
        struct TagItem t[3];
        tag(&t[0], GA_ID, ((struct Gadget *)o)->GadgetID);
        tag(&t[1], LXA_GUIDE_Close, TRUE);
        tag(&t[2], TAG_DONE, 0);
        notify(o, gi, t);
    }
    else if (is(&w, "beep"))
        DisplayBeep(gi ? gi->gi_Screen : NULL);
}

static void press_button(struct Guide *g, Object *o, struct GadgetInfo *gi, WORD i)
{
    struct Str s;

    if (!enabled(g, i))
        return;
    if (i == B_RETRACE)
        request(g, o, gi, REQ_RETRACE, NULL, 0, 0);
    else
    {
        s = target(g, i);
        request(g, o, gi, REQ_GOTO, s.s, s.n, 0);
    }
}

static BOOL remember(struct Guide *g, LONG top)
{
    struct Visit *v = AllocVec(sizeof(*v), MEMF_PUBLIC);
    if (!v)
        return FALSE;
    v->node  = g->node;
    v->file  = g->file;
    v->top   = top;
    v->field = g->field;
    v->next  = g->past;
    g->past  = v;
    return TRUE;
}

/* a cross reference with this name; the line may only count with a node */
static BOOL find_xref(struct Guide *g, struct GuideFile **file, struct GuideNode **node)
{
    UBYTE path[NAMELEN];
    struct XRef *x;
    LONG line = 0, n = length(g->reqarg);

    if (!shared)
        return FALSE;
    path[0] = 0;
    ObtainSemaphoreShared(&shared->lock);
    for (x = (struct XRef *)shared->xrefs.lh_Head; x->xr_Node.ln_Succ; x = (struct XRef *)x->xr_Node.ln_Succ)
    {
        struct Str s = { x->xr_Name, length(x->xr_Name) };
        if (same(&s, g->reqarg, n))
        {
            copy_str(path, NAMELEN, x->xr_File, length(x->xr_File));
            line = x->xr_Line;
            break;
        }
    }
    ReleaseSemaphore(&shared->lock);
    if (!path[0] || !(*file = get_file(g, path)) || !(*file)->nodes)
        return FALSE;
    if (!(*node = find_node(*file, g->reqarg, n)) && line > 0)
        *node = find_node(*file, (const UBYTE *)"main", 4);
    if (*node && line > 0)
        g->reqline = line;
    return *node != NULL;
}

/* "node", "file/node"; 0 or an error */
static LONG find_page(struct Guide *g, struct GadgetInfo *gi, struct GuideFile **file, struct GuideNode **node)
{
    UBYTE path[NAMELEN], *n;
    LONG err;

    *node = g->file->nodes ? find_node(g->file, g->reqarg, length(g->reqarg)) : NULL;
    *file = g->file;
    if (*node || find_xref(g, file, node))
        return 0;
    if ((*node = ask_hosts(g, gi, g->reqarg)))
    {
        *file = (*node)->file;
        return 0;
    }
    copy_str(path, NAMELEN, g->reqarg, length(g->reqarg));
    n = FilePart(path);
    if (n == path)
        return DTERROR_COULDNT_OPEN;
    *PathPart(path) = 0;
    n = FilePart(g->reqarg);
    if (path[length(path) - 1] == ':' || !(*file = get_file(g, path)))
    {
        /* the message names the file */
        err = path[length(path) - 1] == ':' ? DTERROR_UNKNOWN_DATATYPE : IoErr();
        copy_str(g->reqarg, NAMELEN, path, length(path));
        return err ? err : DTERROR_COULDNT_OPEN;
    }
    if (!(*file)->nodes)
        return 0;
    *node = find_node(*file, n, length(n));
    return *node ? 0 : DTERROR_COULDNT_OPEN;
}

/* the object that shows a file of another kind */
static Object *make_sub(struct Guide *g, Object *o, struct GuideFile *f, struct GadgetInfo *gi)
{
    struct TagItem t[7];
    struct Geometry m;
    struct gpLayout l;
    Object *s;

    if (!geometry(g, o, &m))
        return NULL;
    tag(&t[0], DTA_SourceType, DTST_FILE);
    tag(&t[1], GA_Left, m.b.Left);
    tag(&t[2], GA_Top, m.b.Top + m.top - 1);
    tag(&t[3], GA_Width, m.b.Width);
    tag(&t[4], GA_Height, page_height(&m) > 1 ? page_height(&m) - 1 : 0);
    tag(&t[5], DTA_TextAttr, (ULONG)&g->attr);
    tag(&t[6], TAG_DONE, 0);
    if (!(s = NewDTObjectA((APTR)f->name, t)))
        return NULL;
    l.MethodID    = DTM_PROCLAYOUT;
    l.gpl_GInfo   = gi;
    l.gpl_Initial = 1;
    CL_DoMethodA(s, (Msg)&l);
    return s;
}

static void set_super(Class *cl, Object *o, struct TagItem *t)
{
    struct opSet s;
    s.MethodID     = OM_SET;
    s.ops_AttrList = t;
    s.ops_GInfo    = NULL;
    CL_DoSuperMethodA(cl, o, (Msg)&s);
}

/* lay the page out (again) and tell the object's sizes; 0 or an error */
static LONG show(Class *cl, struct Guide *g, Object *o, struct GuideFile *file, struct GuideNode *node, LONG top, LONG field, struct GadgetInfo *gi)
{
    struct DTSpecialInfo *si = special(o);
    struct TagItem t[9];
    struct Geometry m;
    struct Page p;
    Object *sub = NULL;
    LONG vis, total, width, vu, hu = 1;

    if (!geometry(g, o, &m))
        return ERROR_NO_FREE_STORE;
    if (g->opened && g->opened != node)
    {
        /* the links of the page that is still there point into its text */
        struct Seg *s;
        ObtainSemaphore(&si->si_Lock);
        for (s = g->page.segs; s; s = s->next)
            s->cmd.n = 0;
        ReleaseSemaphore(&si->si_Lock);
        close_host_node(g);
    }
    if (node && node->file->host && g->opened != node)
        open_host_node(g, node, gi);
    if (node)
    {
        if (!make_page(g, node, &p, m.b.Width))
            return ERROR_NO_FREE_STORE;
        vu    = (p.font ? p.font : g->font)->tf_YSize + 2;
        vis   = page_height(&m) / vu;
        total = p.rows;
        width = p.width;
    }
    else
    {
        if (!(sub = make_sub(g, o, file, gi)))
        {
            LONG err = IoErr();
            return err ? err : DTERROR_COULDNT_OPEN;
        }
        vu    = get1(sub, DTA_VertUnit);
        hu    = get1(sub, DTA_HorizUnit);
        vis   = get1(sub, DTA_VisibleVert);
        total = get1(sub, DTA_TotalVert);
        width = get1(sub, DTA_TotalHoriz);
        p.segs = p.last = NULL;
        p.text = NULL;
        p.font = NULL;
        p.used = p.rows = p.width = 0;
    }

    if (!g->loaded || g->node != node)
    {
        if (g->loaded && g->node)
            script(&g->node->onclose, g->node->file, g->node);
        if (node)
            script(&node->onopen, node->file, node);
    }
    ObtainSemaphore(&si->si_Lock);
    free_page(&g->page);
    g->page = p;
    if (g->sub)
        DisposeDTObject(g->sub);
    g->sub   = sub;
    g->file  = file;
    g->node  = node;
    g->field = field;
    g->press = NULL;
    g->marked = g->marking = FALSE;
    g->loaded = TRUE;
    g->drawn = FALSE;
    g->visvert = vis;
    if (top > total - vis)
        top = total - vis;
    if (top < 0)
        top = 0;
    tag(&t[0], DTA_VertUnit, vu);
    tag(&t[1], DTA_HorizUnit, hu);
    tag(&t[2], DTA_TopVert, top);
    tag(&t[3], DTA_VisibleVert, vis);
    tag(&t[4], DTA_TotalVert, total);
    tag(&t[5], DTA_TopHoriz, node && node == g->node ? si->si_TopHoriz : 0);
    tag(&t[6], DTA_VisibleHoriz, m.b.Width / (hu > 0 ? hu : 1));
    tag(&t[7], DTA_TotalHoriz, width);
    tag(&t[8], TAG_DONE, 0);
    set_super(cl, o, t);
    if (sub)
    {
        tag(&t[0], DTA_TopVert, top);
        tag(&t[1], TAG_DONE, 0);
        SetAttrsA(sub, t);
    }
    ReleaseSemaphore(&si->si_Lock);
    return 0;
}

static void tell(struct Guide *g, Object *o, struct GadgetInfo *gi)
{
    struct DTSpecialInfo *si = special(o);
    static const struct Str none = { (const UBYTE *)"", 0 };
    const struct Str *name = g->node ? &g->node->title : &none;
    struct TagItem t[13];
    UBYTE title[NAMELEN];

    if (g->node)
        copy_str(title, NAMELEN, name->s, name->n);
    else
        copy_str(title, NAMELEN, g->file->name, length(g->file->name));
    /* OM_NOTIFY's receiver may look at it later: the object keeps it */
    copy_str(g->errname, NAMELEN, title, length(title));
    tag(&t[0], GA_ID, ((struct Gadget *)o)->GadgetID);
    tag(&t[1], DTA_TopVert, si->si_TopVert);
    tag(&t[2], DTA_VisibleVert, si->si_VisVert);
    tag(&t[3], DTA_TotalVert, si->si_TotVert);
    tag(&t[4], DTA_NominalVert, si->si_TotVert);
    tag(&t[5], DTA_TopHoriz, si->si_TopHoriz);
    tag(&t[6], DTA_VisibleHoriz, si->si_VisHoriz);
    tag(&t[7], DTA_TotalHoriz, si->si_TotHoriz);
    tag(&t[8], DTA_NominalHoriz, si->si_TotHoriz);
    tag(&t[9], DTA_Title, (ULONG)g->errname);
    tag(&t[10], DTA_Busy, FALSE);
    tag(&t[11], DTA_Sync, TRUE);
    tag(&t[12], TAG_DONE, 0);
    notify(o, gi, t);
}

static void tell_error(struct Guide *g, Object *o, struct GadgetInfo *gi, LONG err)
{
    struct TagItem t[6];

    special(o)->si_VisVert = g->visvert;        /* datatypesclass took the whole object */
    copy_str(g->errname, NAMELEN, g->reqarg, length(g->reqarg));
    tag(&t[0], GA_ID, ((struct Gadget *)o)->GadgetID);
    tag(&t[1], DTA_Busy, FALSE);
    tag(&t[2], DTA_ErrorLevel, RETURN_WARN);
    tag(&t[3], DTA_ErrorNumber, err);
    tag(&t[4], DTA_ErrorString, (ULONG)g->errname);
    tag(&t[5], TAG_DONE, 0);
    notify(o, gi, t);
}

static void run_command(const UBYTE *line)
{
    struct TagItem t[5];
    BPTR in, out;

    in  = Open((STRPTR)"NIL:", MODE_OLDFILE);
    out = Open((STRPTR)"NIL:", MODE_NEWFILE);
    tag(&t[0], SYS_Input, in);
    tag(&t[1], SYS_Output, out);
    tag(&t[2], SYS_Asynch, TRUE);
    tag(&t[3], SYS_UserShell, TRUE);
    tag(&t[4], TAG_DONE, 0);
    if (SystemTagList((STRPTR)line, t) == -1)
    {
        if (in)  Close(in);
        if (out) Close(out);
    }
}

/* on the layout process */
static ULONG async_layout(Class *cl, struct Guide *g, Object *o, struct GadgetInfo *gi)
{
    do
    {
        struct GuideFile *file;
        struct GuideNode *node;
        struct Visit *v;
        WORD req = g->req;
        LONG err, top = special(o)->si_TopVert;
        BOOL first;

        g->req = REQ_NONE;
        switch (req)
        {
            case REQ_NONE:              /* a new size */
                if (!(err = show(cl, g, o, g->file, g->node, top, g->field, gi)))
                    tell(g, o, gi);
                else
                    tell_error(g, o, gi, err);
                break;

            case REQ_GOTO:
                /* a guide that showed nothing yet comes up with its first
                 * page and stays there when the link leads nowhere */
                first = !g->loaded && g->node && !show(cl, g, o, g->file, g->node, 0, 0, gi);
                err = find_page(g, gi, &file, &node);
                if (!err && !remember(g, top))
                    err = ERROR_NO_FREE_STORE;
                if (!err && (err = show(cl, g, o, file, node, g->reqline > 0 ? g->reqline - 1 : 0, 0, gi)))
                {
                    v = g->past;
                    g->past = v->next;
                    FreeVec(v);
                }
                if (err && !first)
                    tell_error(g, o, gi, err);
                else
                    tell(g, o, gi);
                break;

            case REQ_RETRACE:
                if (!(v = g->past))
                    break;
                g->past = v->next;
                if (!(err = show(cl, g, o, v->file, v->node, v->top, v->field, gi)))
                    tell(g, o, gi);
                else
                    tell_error(g, o, gi, err);
                FreeVec(v);
                break;

            case REQ_RUN:
                run_command(g->reqarg);
                special(o)->si_VisVert = g->visvert;    /* datatypesclass took the whole object */
                break;

            case REQ_REXX:
                if (shared)
                    shared->rexx(g->reqarg, g->reqline != 0, g->port);
                special(o)->si_VisVert = g->visvert;
                break;
        }
    } while (g->req != REQ_NONE);
    return g->page.rows;
}

/* ---- the mouse ----------------------------------------------------------- */

static WORD button_at(struct Geometry *m, LONG x, LONG y)
{
    LONG c = x / (m->bw + 2), r = y / (m->bh + 2);

    if (x < 0 || y < 0 || c >= m->cols || r * m->cols + c >= B_COUNT || x % (m->bw + 2) >= m->bw || y % (m->bh + 2) >= m->bh)
        return -1;
    return r * m->cols + c;
}

static struct Seg *link_at(struct Guide *g, Object *o, struct Geometry *m, LONG x, LONG y)
{
    struct DTSpecialInfo *si = special(o);
    LONG row = y - m->top + 1, vu = page_font(g)->tf_YSize + 2;
    struct Seg *s;

    if (row < 0 || g->sub || x < 0 || x >= m->b.Width)
        return NULL;
    row = row / vu;
    if (row >= si->si_VisVert)
        return NULL;
    row += si->si_TopVert;
    x += si->si_TopHoriz;
    for (s = g->page.segs; s; s = s->next)
        if (s->link && s->row == row && x >= s->x && x < s->x + s->w)
            return s;
    return NULL;
}

static ULONG to_sub(struct Guide *g, struct gpInput *i, struct Geometry *m)
{
    struct gpInput c = *i;
    c.gpi_Mouse.Y -= m->top - 1;
    return CL_DoMethodA(g->sub, (Msg)&c);
}

static void mark_to(struct Guide *g, Object *o, struct Geometry *m, LONG x, LONG y)
{
    LONG vu = page_font(g)->tf_YSize + 2, row = (y - m->top + 1) / vu;
    g->mx1 = x + special(o)->si_TopHoriz;
    g->my1 = (row < 0 ? 0 : row) + special(o)->si_TopVert;
}

static ULONG go_active(struct Guide *g, Object *o, struct gpInput *i)
{
    struct Geometry m;
    LONG x = i->gpi_Mouse.X, y = i->gpi_Mouse.Y;

    if (!i->gpi_IEvent || !geometry(g, o, &m) || !g->loaded)
        return GMR_NOREUSE;
    g->press  = NULL;
    g->inside = TRUE;
    if ((g->button = button_at(&m, x, y)) >= 0)
    {
        if (!enabled(g, g->button))
        {
            g->button = -1;
            return GMR_NOREUSE;
        }
        redraw_button(g, o, i->gpi_GInfo, g->button);
        return GMR_MEACTIVE;
    }
    if (g->sub)
        return to_sub(g, i, &m);
    if ((g->press = link_at(g, o, &m, x, y)))
    {
        select_field(g, o, i->gpi_GInfo, number_of(g, g->press));
        redraw(g, o, i->gpi_GInfo, g->press->row, g->press->row, FALSE);
    }
    else if (special(o)->si_Flags & DTSIF_DRAGSELECT)
    {
        g->marking = TRUE;
        mark_to(g, o, &m, x, y);
        g->mx0 = g->mx1;
        g->my0 = g->my1;
        special(o)->si_Flags |= DTSIF_DRAGGING;
    }
    return GMR_MEACTIVE;
}

static ULONG handle_input(struct Guide *g, Object *o, struct gpInput *i)
{
    struct InputEvent *ie = i->gpi_IEvent;
    struct Geometry m;
    LONG x = i->gpi_Mouse.X, y = i->gpi_Mouse.Y;
    BOOL in;

    if (!geometry(g, o, &m))
        return GMR_NOREUSE;
    if (g->sub && g->button < 0)
        return to_sub(g, i, &m);
    if (g->button >= 0)
    {
        in = button_at(&m, x, y) == g->button;
        if (in != g->inside)
        {
            g->inside = in;
            redraw_button(g, o, i->gpi_GInfo, g->button);
        }
    }
    else if (g->press)
    {
        in = link_at(g, o, &m, x, y) == g->press;
        if (in != g->inside)
        {
            g->inside = in;
            redraw(g, o, i->gpi_GInfo, g->press->row, g->press->row, FALSE);
        }
    }
    else if (g->marking)
        mark_to(g, o, &m, x, y);

    if (ie && ie->ie_Class == IECLASS_RAWMOUSE)
    {
        if (ie->ie_Code == SELECTUP)
        {
            if (i->gpi_Termination)
                *i->gpi_Termination = 0;
            return GMR_NOREUSE | GMR_VERIFY;
        }
        if (ie->ie_Code == MENUDOWN)
        {
            g->inside = FALSE;
            if (g->button >= 0)
                redraw_button(g, o, i->gpi_GInfo, g->button);
            else if (g->press)
                redraw(g, o, i->gpi_GInfo, g->press->row, g->press->row, FALSE);
            return GMR_REUSE;
        }
    }
    return GMR_MEACTIVE;
}

/* what was pressed is done now: the gadget's own message comes first */
static void go_inactive(struct Guide *g, Object *o, struct GadgetInfo *gi, BOOL abort)
{
    struct DTSpecialInfo *si = special(o);
    WORD button = g->button;
    struct Seg *s = g->press;
    BOOL in = g->inside;

    ((struct Gadget *)o)->Flags &= ~GFLG_SELECTED;
    g->button = -1;
    special(o)->si_VertUnit = special(o)->si_HorizUnit = 0;     /* until a page is there */
    g->press  = NULL;
    g->inside = FALSE;
    if (button >= 0)
    {
        if (in)
            redraw_button(g, o, gi, button);
        if (in && !abort)
            press_button(g, o, gi, button);
    }
    else if (s)
    {
        if (in)
            redraw(g, o, gi, s->row, s->row, FALSE);
        if (in && !abort)
            run(g, o, gi, s->cmd);
    }
    else if (g->marking)
    {
        struct TagItem t[6];
        LONG hu = si->si_HorizUnit;
        g->marking = FALSE;
        g->marked  = TRUE;
        g->domain.MinX = g->mx0 < g->mx1 ? g->mx0 : g->mx1;
        g->domain.MaxX = (g->mx0 < g->mx1 ? g->mx1 : g->mx0) + hu;
        g->domain.MinY = g->my0 < g->my1 ? g->my0 : g->my1;
        g->domain.MaxY = g->my0 < g->my1 ? g->my1 : g->my0;
        si->si_Flags = (si->si_Flags & ~(DTSIF_DRAGGING | DTSIF_DRAGSELECT)) | DTSIF_HIGHLIGHT;
        tag(&t[0], GA_ID, ((struct Gadget *)o)->GadgetID);
        tag(&t[1], TDTA_WordSelect, (ULONG)"");
        tag(&t[2], DTA_TopVert, si->si_TopVert);
        tag(&t[3], DTA_TopHoriz, si->si_TopHoriz);
        tag(&t[4], DTA_Busy, FALSE);
        tag(&t[5], TAG_DONE, 0);
        notify(o, gi, t);
    }
}

/* ---- copying and saving -------------------------------------------------- */

struct Out
{
    STRPTR buf;                 /* NULL: count only */
    LONG   n;
};

static void put(struct Out *u, UBYTE c)
{
    if (u->buf)
        u->buf[u->n] = c;
    u->n++;
}

static void put_sgr(struct Out *u, LONG v)
{
    put(u, 27);
    put(u, '[');
    if (v > 9)
        put(u, '0' + v / 10);
    put(u, '0' + v % 10);
    put(u, 'm');
}

/* the page as text with ANSI styles and colours; only the marked part, without
 * them, when there is one */
static void page_text(struct Guide *g, const UWORD *pens, struct Out *u)
{
    struct TextFont *f = page_font(g);
    LONG row = 0, x = 0, style = -1, fg = -1, bg = -1, sp, i;
    LONG r0 = 0, r1 = 0x7fffffff, x0 = 0, x1 = 0x7fffffff;
    struct RastPort rp;
    struct Seg *s;

    InitRastPort(&rp);
    SetFont(&rp, f);
    if ((sp = (UWORD)TextLength(&rp, (STRPTR)" ", 1)) < 1)
        sp = 1;
    if (g->marked)
    {
        BOOL down = g->my0 < g->my1 || (g->my0 == g->my1 && g->mx0 <= g->mx1);
        r0 = down ? g->my0 : g->my1;
        r1 = down ? g->my1 : g->my0;
        x0 = down ? g->mx0 : g->mx1;
        x1 = down ? g->mx1 : g->mx0;
        row = r0;
    }
    for (s = g->page.segs; s; s = s->next)
    {
        LONG left = s->x;

        if (s->row < r0 || s->row > r1)
            continue;
        while (row < s->row)
        {
            put(u, '\n');
            row++;
            x = 0;
        }
        for (; x + sp <= s->x && (row > r0 || s->x > x0); x += sp)
            if (row > r0 || x >= x0)
                put(u, ' ');
        if (!g->marked && (style != s->style || fg != pens[s->fg] || bg != pens[s->bg]))
        {
            style = s->style;
            fg = pens[s->fg];
            bg = pens[s->bg];
            put_sgr(u, 0);
            if (style & FSF_BOLD)       put_sgr(u, 1);
            if (style & FSF_ITALIC)     put_sgr(u, 3);
            if (style & FSF_UNDERLINED) put_sgr(u, 4);
            put_sgr(u, 30 + (fg & 7));
            put_sgr(u, 40 + (bg & 7));
        }
        for (i = 0; i < s->len; i++)
        {
            LONG w = (UWORD)TextLength(&rp, s->text + i, 1);
            if ((row > r0 || left + w > x0) && (row < r1 || left <= x1))
                put(u, s->text[i]);
            left += w;
        }
        x = s->x + s->w;
    }
    if (!g->marked)
        for (; row < g->page.rows; row++)
            put(u, '\n');
}

static BOOL write_ftxt(struct IFFHandle *iff, STRPTR s, LONG n)
{
    return !PushChunk(iff, ID_FTXT, ID_FORM, IFFSIZE_UNKNOWN) && !PushChunk(iff, 0, ID_CHRS, n) &&
           WriteChunkBytes(iff, s, n) == n && !PopChunk(iff) && !PopChunk(iff);
}

/* to a file, or to the clipboard (fh 0) */
static ULONG save(struct Guide *g, Object *o, struct GadgetInfo *gi, BPTR fh, BOOL raw)
{
    struct IFFHandle *iff;
    struct Out u = { NULL, 0 };
    STRPTR buf;
    BOOL ok = FALSE;

    ObtainSemaphore(&special(o)->si_Lock);
    page_text(g, pens_of(gi), &u);
    if ((buf = AllocVec(u.n + 1, MEMF_PUBLIC)))
    {
        u.buf = buf;
        u.n = 0;
        page_text(g, pens_of(gi), &u);
    }
    ReleaseSemaphore(&special(o)->si_Lock);
    if (!buf)
        return FALSE;
    if (raw)
        ok = Write(fh, buf, u.n) == u.n;
    else if ((iff = AllocIFF()))
    {
        iff->iff_Stream = fh ? (ULONG)fh : (ULONG)OpenClipboard(0);
        if (iff->iff_Stream)
        {
            if (fh)
                InitIFFasDOS(iff);
            else
                InitIFFasClip(iff);
            if (!OpenIFF(iff, IFFF_WRITE))
            {
                ok = write_ftxt(iff, buf, u.n);
                CloseIFF(iff);
            }
            if (!fh)
                CloseClipboard((struct ClipboardHandle *)iff->iff_Stream);
        }
        FreeIFF(iff);
    }
    FreeVec(buf);
    return ok;
}

/* ---- the class ----------------------------------------------------------- */

static ULONG trigger(struct Guide *g, Object *o, struct dtTrigger *t)
{
    LONG n = 0;
    struct Seg *s;

    switch (t->dtt_Function & STMF_METHOD_MASK)
    {
        case STM_CONTENTS:    press_button(g, o, t->dtt_GInfo, B_CONTENTS); break;
        case STM_INDEX:       press_button(g, o, t->dtt_GInfo, B_INDEX); break;
        case STM_RETRACE:     press_button(g, o, t->dtt_GInfo, B_RETRACE); break;
        case STM_BROWSE_PREV: press_button(g, o, t->dtt_GInfo, B_PREV); break;
        case STM_BROWSE_NEXT: press_button(g, o, t->dtt_GInfo, B_NEXT); break;

        case STM_NEXT_FIELD:
        case STM_PREV_FIELD:
            for (s = g->page.segs; s; s = s->next)
                if (s->link)
                    n++;
            if (n)
                select_field(g, o, t->dtt_GInfo, (g->field + ((t->dtt_Function & STMF_METHOD_MASK) == STM_NEXT_FIELD ? 1 : n - 1)) % n);
            break;

        case STM_ACTIVATE_FIELD:
            if ((s = link_number(g, g->field)))
                run(g, o, t->dtt_GInfo, s->cmd);
            break;

        case STM_COMMAND:
            if (t->dtt_Data)
            {
                struct Str c;
                c.s = t->dtt_Data;
                c.n = length(c.s);
                run(g, o, t->dtt_GInfo, c);
            }
            break;
    }
    return TRUE;
}

static BOOL open_guide(struct Guide *g, Object *o)
{
    struct TextAttr *ta = (struct TextAttr *)get1(o, DTA_TextAttr);
    BPTR fh = (BPTR)get1(o, DTA_Handle);

    if (ta && ta->ta_Name)
        g->font = open_font(ta);
    if (!g->font)
    {
        struct TextAttr def;
        def.ta_Name  = (STRPTR)GfxBase->DefaultFont->tf_Message.mn_Node.ln_Name;
        def.ta_YSize = GfxBase->DefaultFont->tf_YSize;
        def.ta_Style = FS_NORMAL;
        def.ta_Flags = 0;
        if (!(g->font = open_font(&def)))
            return FALSE;
    }
    g->attr.ta_Name  = (STRPTR)g->font->tf_Message.mn_Node.ln_Name;
    g->attr.ta_YSize = g->font->tf_YSize;
    g->attr.ta_Style = g->font->tf_Style;
    g->attr.ta_Flags = g->font->tf_Flags;
    if (get1(o, DTA_SourceType) != DTST_FILE || !fh || !(g->file = g->files = read_file(fh)))
        return FALSE;
    if (!g->file->nodes)
    {
        SetIoErr(DTERROR_NOT_ENOUGH_DATA);
        return FALSE;
    }
    SetIoErr(0);
    if (!(g->node = find_node(g->file, g->first[0] ? g->first : (UBYTE *)"main", g->first[0] ? length(g->first) : 4)) && g->first[0] &&
        (g->node = ask_hosts(g, NULL, g->first)))
        g->file = g->node->file;
    if (!g->node)
        return FALSE;
    file_opened(g->files);
    return TRUE;
}

static Object *new_guide(Class *cl, Object *o, Msg msg)
{
    struct Guide *g;
    struct TagItem *tags = ((struct opSet *)msg)->ops_AttrList;
    STRPTR name;
    UBYTE *z;
    ULONG i;

    if (!(o = (Object *)CL_DoSuperMethodA(cl, o, msg)))
        return 0;
    g = INST_DATA(cl, o);
    for (z = (UBYTE *)g, i = 0; i < sizeof(*g); i++)
        z[i] = 0;
    g->button = -1;
    special(o)->si_VertUnit = special(o)->si_HorizUnit = 0;     /* until a page is there */
    if ((name = (STRPTR)GetTagData(DTA_NodeName, 0, tags)))
        copy_str(g->first, sizeof(g->first), name, length(name));
    if (!(g->group = GetTagData(LXA_GUIDE_HelpGroup, 0, tags)))
        g->group = GetUniqueID();
    g->port = (const UBYTE *)GetTagData(LXA_GUIDE_RexxPort, 0, tags);
    SetIoErr(0);
    if (!open_guide(g, o))
    {
        LONG err = IoErr();
        CL_CoerceMethodA(cl, o, (Msg)&(ULONG){ OM_DISPOSE });
        SetIoErr(err);
        return 0;
    }
    return o;
}

static void dispose_guide(struct Guide *g)
{
    struct GuideFile *f;
    struct Visit *v;

    if (g->sub)
        DisposeDTObject(g->sub);
    if (g->loaded && g->node)
        script(&g->node->onclose, g->node->file, g->node);
    close_host_node(g);
    free_page(&g->page);
    while ((v = g->past))
    {
        g->past = v->next;
        FreeVec(v);
    }
    while ((f = g->files))
    {
        g->files = f->next;
        free_file(f);
    }
    if (g->font)
        CloseFont(g->font);
}

static void set_guide(Class *cl, struct Guide *g, Object *o, struct opSet *msg)
{
    struct DTSpecialInfo *si = special(o);
    LONG x = si->si_TopHoriz, y = si->si_TopVert;

    CL_DoSuperMethodA(cl, o, (Msg)msg);
    if (x == si->si_TopHoriz && y == si->si_TopVert)
    {
        if (!g->drawn && has_sizes(msg->ops_AttrList))
            redraw(g, o, msg->ops_GInfo, ALL_ROWS, TRUE);
        return;
    }
    if (g->sub)
    {
        struct TagItem t[3];
        tag(&t[0], DTA_TopVert, si->si_TopVert);
        tag(&t[1], DTA_TopHoriz, si->si_TopHoriz);
        tag(&t[2], TAG_DONE, 0);
        SetAttrsA(g->sub, t);
    }
    redraw(g, o, msg->ops_GInfo, ALL_ROWS, FALSE);
}

/* the layout process holds the lock while it changes the page; the input
 * task must not wait for it */
static ULONG input(struct Guide *g, Object *o, Msg msg)
{
    struct SignalSemaphore *lock = &special(o)->si_Lock;
    ULONG r = 0;

    if (!AttemptSemaphore(lock))
    {
        if (msg->MethodID == GM_GOINACTIVE)
        {
            g->button = -1;
            g->press  = NULL;
            g->inside = g->marking = FALSE;
        }
        return msg->MethodID == GM_HANDLEINPUT ? GMR_MEACTIVE : GMR_NOREUSE;
    }
    if (msg->MethodID == GM_GOACTIVE)
        r = go_active(g, o, (struct gpInput *)msg);
    else if (msg->MethodID == GM_HANDLEINPUT)
        r = handle_input(g, o, (struct gpInput *)msg);
    else if (g->sub && g->button < 0)
        r = CL_DoMethodA(g->sub, msg);
    else
        go_inactive(g, o, ((struct gpGoInactive *)msg)->gpgi_GInfo, ((struct gpGoInactive *)msg)->gpgi_Abort != 0);
    ReleaseSemaphore(lock);
    return r;
}

static ULONG write_guide(struct Guide *g, Object *o, struct dtWrite *w)
{
    BOOL was = g->marked;
    ULONG r;

    if (g->sub)
        return CL_DoMethodA(g->sub, (Msg)w);
    if (!w->dtw_FileHandle)
        return TRUE;
    g->marked = FALSE;                  /* always the whole page */
    r = save(g, o, w->dtw_GInfo, w->dtw_FileHandle, w->dtw_Mode == DTWM_RAW);
    g->marked = was;
    return r;
}

ULONG classlib_Dispatcher(register Class *cl __asm("a0"), register Object *o __asm("a2"),
                          register Msg msg __asm("a1"))
{
    struct Guide *g;

    if (msg->MethodID == OM_NEW)
        return (ULONG)new_guide(cl, o, msg);
    g = INST_DATA(cl, o);
    switch (msg->MethodID)
    {
        case OM_DISPOSE:
            dispose_guide(g);
            break;

        case OM_GET:
        {
            struct opGet *m = (struct opGet *)msg;
            switch (m->opg_AttrID)
            {
                case DTA_Methods:        *m->opg_Storage = (ULONG)guide_methods; return TRUE;
                case DTA_TriggerMethods: *m->opg_Storage = (ULONG)guide_triggers; return TRUE;
                case DTA_TextAttr:
                    if (!CL_DoSuperMethodA(cl, o, msg))
                        *m->opg_Storage = 0;
                    return TRUE;
                case DTA_SelectDomain:   *m->opg_Storage = g->marked ? (ULONG)&g->domain : 0; return TRUE;
            }
            break;
        }

        case OM_SET:
        case OM_UPDATE:
            set_guide(cl, g, o, (struct opSet *)msg);
            return 0;

        case GM_LAYOUT:
        {
            struct gpLayout *l = (struct gpLayout *)msg;
            struct TagItem t[3];

            CL_DoSuperMethodA(cl, o, msg);
            tag(&t[0], GA_ID, ((struct Gadget *)o)->GadgetID);
            tag(&t[1], DTA_Busy, TRUE);
            tag(&t[2], TAG_DONE, 0);
            notify(o, l->gpl_GInfo, t);
            return DoAsyncLayout(o, l);
        }

        case DTM_PROCLAYOUT:
            CL_DoSuperMethodA(cl, o, msg);
            return show(cl, g, o, g->file, g->node, special(o)->si_TopVert, g->field, ((struct gpLayout *)msg)->gpl_GInfo) == 0;

        case DTM_ASYNCLAYOUT:
            CL_DoSuperMethodA(cl, o, msg);
            return async_layout(cl, g, o, ((struct gpLayout *)msg)->gpl_GInfo);

        case GM_HITTEST:
            return GMR_GADGETHIT;

        case GM_GOACTIVE:
        case GM_HANDLEINPUT:
        case GM_GOINACTIVE:
            return input(g, o, msg);

        case GM_RENDER:
            render(g, o, ((struct gpRender *)msg)->gpr_RPort, ((struct gpRender *)msg)->gpr_GInfo, ALL_ROWS, TRUE);
            return 0;

        case DTM_GOTO:
        {
            struct dtGoto *m = (struct dtGoto *)msg;
            if (m->dtg_NodeName)
                request(g, o, m->dtg_GInfo, REQ_GOTO, m->dtg_NodeName, length(m->dtg_NodeName), 0);
            return TRUE;
        }

        case DTM_TRIGGER:
            return trigger(g, o, (struct dtTrigger *)msg);

        case DTM_CLEARSELECTED:
            if (g->sub)
                return CL_DoMethodA(g->sub, msg);
            g->marked = g->marking = FALSE;
            special(o)->si_Flags &= ~(DTSIF_HIGHLIGHT | DTSIF_DRAGGING | DTSIF_DRAGSELECT);
            return 0;

        case DTM_COPY:
            if (g->sub)
                return CL_DoMethodA(g->sub, msg);
            return save(g, o, ((struct dtGeneral *)msg)->dtg_GInfo, 0, FALSE);

        case DTM_WRITE:
            return write_guide(g, o, (struct dtWrite *)msg);

        case DTM_PRINT:
            LXA_UNIMPLEMENTED("datatypes", "PrintDTObjectA", "stub: no printing (Phase 253)");
            return 0;
    }
    return CL_DoSuperMethodA(cl, o, msg);
}
