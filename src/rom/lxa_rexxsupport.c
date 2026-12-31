/*
 * lxa rexxsupport.library
 *
 * The ARexx support library of Workbench 3.1: AmigaOS functions for ARexx
 * programs, loaded with addlib('rexxsupport.library', 0, -30, 0).  The
 * library has one function, the query entry at -30: A0 is a RexxMsg whose
 * ARG0 is the function's name; it returns an ARexx error number in D0 (1:
 * not a function of this library) and the result argstring in A0.
 *
 * Results, argument checks and error numbers follow the reference
 * (tests/probes/rexx/support.c).  One difference is deliberate: 3.1's
 * FORWARD() crashes the machine when the other port exists; here it
 * passes the packet on and returns 1.
 *
 * Copyright (C) 2026 by G. Bartsch. Licensed under the MIT License.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <exec/initializers.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>

#include <dos/dos.h>
#include <dos/dosextens.h>
#include <clib/dos_protos.h>
#include <inline/dos.h>

#include <rexx/rxslib.h>
#include <rexx/storage.h>
#include <clib/rexxsyslib_protos.h>
#include <inline/rexxsyslib.h>

#include "util.h"

struct ExecBase   *SysBase     = NULL;
struct DosLibrary *DOSBase     = NULL;
struct RxsLib     *RexxSysBase = NULL;

#include "lxa_rexxport.h"

#define VERSION    34
#define REVISION   9
#define EXLIBNAME  "rexxsupport"
#define EXLIBVER   " 34.9 (31.12.2026)"

/* lib_PosSize on 3.1: three private longwords behind the Library */
#define SUPPORT_POSSIZE (sizeof(struct Library) + 12)

char __aligned _g_rexxsupport_ExLibName [] = EXLIBNAME ".library";
char __aligned _g_rexxsupport_ExLibID   [] = EXLIBNAME EXLIBVER;
char __aligned _g_rexxsupport_Copyright [] = "(C)opyright 2026 by G. Bartsch. Licensed under the MIT License.";

char __aligned _g_rexxsupport_VERSTRING [] = "\0$VER: " EXLIBNAME EXLIBVER;

/* ARexx error numbers */
#define E_OK        0
#define E_NOTFOUND  1       /* the query entry's "not mine" */
#define E_MEMORY    3
#define E_ARGCOUNT  17
#define E_ARGUMENT  18

/* a call: the arguments and the result */
struct Call
{
    struct RexxMsg *msg;
    LONG            argc;
    UBYTE          *result;
};

#define ARG(c, n) ((UBYTE *)(c)->msg->rm_Args[n])

/*
 * Arguments and results
 */

static UBYTE upper(UBYTE ch)
{
    return ch >= 'a' && ch <= 'z' ? ch - 32 : ch;
}

static BOOL same(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static LONG ret_string(struct Call *c, const void *s, ULONG len)
{
    c->result = (UBYTE *)CreateArgstring((STRPTR)s, len);
    return c->result ? E_OK : E_MEMORY;
}

static LONG ret_ptr(struct Call *c, ULONG value)
{
    return ret_string(c, &value, 4);
}

/* decimal text at buf (at least 12 bytes); returns its length */
static ULONG number_text(LONG value, char *buf)
{
    char tmp[12];
    ULONG v = value < 0 ? -(ULONG)value : (ULONG)value;
    ULONG n = 0, len = 0;

    do {
        tmp[n++] = '0' + v % 10;
        v /= 10;
    } while (v);
    if (value < 0)
        buf[len++] = '-';
    while (n)
        buf[len++] = tmp[--n];
    return len;
}

static LONG ret_number(struct Call *c, LONG value)
{
    char buf[12];

    return ret_string(c, buf, number_text(value, buf));
}

/* a whole number as ARexx writes it: blanks around it, "1E1", "2.0" */
static BOOL get_number(UBYTE *arg, LONG *value)
{
    const UBYTE *s = arg, *d;
    BOOL neg = FALSE, point = FALSE, any = FALSE;
    LONG scale = 0, e = 0;
    ULONG v = 0;

    if (!s)
        return FALSE;
    while (*s == ' ')
        s++;
    if (*s == '-' || *s == '+') {
        neg = *s++ == '-';
        while (*s == ' ')
            s++;
    }
    for (d = s; (*d >= '0' && *d <= '9') || (*d == '.' && !point); d++) {
        if (*d == '.')
            point = TRUE;
        else {
            any = TRUE;
            if (point)
                scale--;
        }
    }
    if (!any)
        return FALSE;
    if (*d == 'e' || *d == 'E') {
        BOOL eneg = FALSE;

        d++;
        if (*d == '-' || *d == '+')
            eneg = *d++ == '-';
        if (*d < '0' || *d > '9')
            return FALSE;
        for (; *d >= '0' && *d <= '9'; d++)
            if (e < 1000)
                e = e * 10 + (*d - '0');
        if (eneg)
            e = -e;
    }
    while (*d == ' ')
        d++;
    if (*d || (ULONG)(d - arg) != LengthArgstring(arg))
        return FALSE;

    /* digits before the scaled point count, those behind it must be 0 */
    scale += e;
    for (d = s, e = 0; (*d >= '0' && *d <= '9') || *d == '.'; d++)
        if (*d != '.')
            e++;
    e += scale;                 /* number of integer digits */
    for (d = s; (*d >= '0' && *d <= '9') || *d == '.'; d++) {
        if (*d == '.')
            continue;
        if (e > 0) {
            if (v > 214748364)
                return FALSE;
            v = v * 10 + (*d - '0');
            if (v > 0x7fffffff)
                return FALSE;
        } else if (*d != '0')
            return FALSE;
        e--;
    }
    for (; e > 0 && v; e--) {
        if (v > 214748364)
            return FALSE;
        v *= 10;
    }
    *value = neg ? -(LONG)v : (LONG)v;
    return TRUE;
}

/* a four byte string: an address or flags */
static BOOL get_ptr(UBYTE *arg, ULONG *value)
{
    if (!arg || LengthArgstring(arg) != 4)
        return FALSE;
    *value = ((ULONG)arg[0] << 24) | ((ULONG)arg[1] << 16) | ((ULONG)arg[2] << 8) | arg[3];
    return TRUE;
}

/* a string being put together; the buffer grows */
struct Text
{
    char *buf;
    ULONG len, size;
    BOOL  failed;
};

static void text_add(struct Text *t, const char *s, ULONG len)
{
    ULONG i;

    if (t->len + len > t->size) {
        ULONG size = (t->len + len) * 2 + 256;
        char *nb = AllocMem(size, MEMF_PUBLIC);

        if (!nb) {
            t->failed = TRUE;
            return;
        }
        for (i = 0; i < t->len; i++)
            nb[i] = t->buf[i];
        if (t->buf)
            FreeMem(t->buf, t->size);
        t->buf = nb;
        t->size = size;
    }
    for (i = 0; i < len; i++)
        t->buf[t->len++] = s[i];
}

static LONG ret_text(struct Call *c, struct Text *t)
{
    LONG err = E_MEMORY;

    if (!t->failed)
        err = ret_string(c, t->buf ? t->buf : "", t->len);
    if (t->buf)
        FreeMem(t->buf, t->size);
    return err;
}

/* the separator argument: its first character, a blank without one */
static char separator(UBYTE *arg)
{
    return arg && LengthArgstring(arg) ? arg[0] : ' ';
}

/*
 * Memory and addresses
 */

static LONG fn_allocmem(struct Call *c)
{
    LONG size;
    ULONG attr = MEMF_PUBLIC;
    APTR mem;

    if (!get_number(ARG(c, 1), &size) || size <= 0)
        return E_ARGUMENT;
    if (c->argc == 2 && !get_ptr(ARG(c, 2), &attr))
        return E_ARGUMENT;
    mem = AllocMem(size, attr);
    if (!mem)
        return E_MEMORY;
    return ret_ptr(c, (ULONG)mem);
}

static LONG fn_freemem(struct Call *c)
{
    ULONG mem;
    LONG size;

    if (!get_ptr(ARG(c, 1), &mem) || !mem || !get_number(ARG(c, 2), &size) || size <= 0)
        return E_ARGUMENT;
    FreeMem((APTR)mem, size);
    return ret_number(c, 1);
}

static LONG fn_null(struct Call *c)
{
    return ret_ptr(c, 0);
}

static LONG fn_next(struct Call *c)
{
    ULONG addr;
    LONG offset = 0;

    if (!get_ptr(ARG(c, 1), &addr) || (ARG(c, 2) && !get_number(ARG(c, 2), &offset)))
        return E_ARGUMENT;
    return ret_ptr(c, *(ULONG *)(addr + offset));
}

static LONG fn_offset(struct Call *c)
{
    ULONG addr;
    LONG offset;

    if (!get_ptr(ARG(c, 1), &addr) || !get_number(ARG(c, 2), &offset))
        return E_ARGUMENT;
    return ret_ptr(c, addr + offset);
}

static LONG fn_baddr(struct Call *c)
{
    ULONG bptr;

    if (!get_ptr(ARG(c, 1), &bptr))
        return E_ARGUMENT;
    return ret_ptr(c, bptr << 2);
}

/*
 * Tasks and time
 */

/* both return the nesting count they leave behind (-1: switching allowed) */
static LONG fn_forbid(struct Call *c)
{
    Forbid();
    return ret_number(c, SysBase->TDNestCnt);
}

static LONG fn_permit(struct Call *c)
{
    LONG err, nest;

    /* the count is this task's only while switching is off */
    Forbid();
    nest = SysBase->TDNestCnt - 2;
    err = ret_number(c, nest);
    Permit();
    Permit();
    return err;
}

static LONG fn_delay(struct Call *c)
{
    LONG ticks;

    if (!get_number(ARG(c, 1), &ticks) || ticks < 0)
        return E_ARGUMENT;
    if (ticks)
        Delay(ticks);
    return ret_number(c, 0);
}

/*
 * Files and drawers
 */

static LONG fn_makedir(struct Call *c)
{
    BPTR lock;

    lock = CreateDir((STRPTR)ARG(c, 1));
    if (lock)
        UnLock(lock);
    return ret_number(c, lock ? 1 : 0);
}

static LONG fn_delete(struct Call *c)
{
    return ret_number(c, DeleteFile((STRPTR)ARG(c, 1)) ? 1 : 0);
}

static LONG fn_rename(struct Call *c)
{
    return ret_number(c, Rename((STRPTR)ARG(c, 1), (STRPTR)ARG(c, 2)) ? 1 : 0);
}

static LONG fn_showdir(struct Call *c)
{
    struct Text t = { NULL, 0, 0, FALSE };
    struct FileInfoBlock *fib;
    UBYTE type = 'A';
    char sep = separator(ARG(c, 3));
    BPTR lock;
    BOOL first = TRUE;

    if (ARG(c, 2) && LengthArgstring(ARG(c, 2)))
        type = upper(ARG(c, 2)[0]);
    if (type != 'A' && type != 'F' && type != 'D')
        return E_ARGUMENT;
    fib = AllocDosObject(DOS_FIB, NULL);
    if (!fib)
        return E_MEMORY;
    lock = Lock((STRPTR)ARG(c, 1), ACCESS_READ);
    if (lock && Examine(lock, fib) && fib->fib_DirEntryType > 0) {
        while (ExNext(lock, fib)) {
            if ((type == 'F' && fib->fib_DirEntryType > 0) ||
                (type == 'D' && fib->fib_DirEntryType < 0))
                continue;
            if (!first)
                text_add(&t, &sep, 1);
            first = FALSE;
            text_add(&t, (char *)fib->fib_FileName, strlen((char *)fib->fib_FileName));
        }
    }
    if (lock)
        UnLock(lock);
    FreeDosObject(DOS_FIB, fib);
    return ret_text(c, &t);
}

static void text_number(struct Text *t, LONG value)
{
    char buf[14];
    ULONG n = number_text(value, buf);

    buf[n++] = ' ';
    text_add(t, buf, n);
}

/* "type size blocks protection days minutes ticks comment" */
static LONG fn_statef(struct Call *c)
{
    static const char bits[] = "HSPARWED";
    struct Text t = { NULL, 0, 0, FALSE };
    struct FileInfoBlock *fib;
    BPTR lock;

    fib = AllocDosObject(DOS_FIB, NULL);
    if (!fib)
        return E_MEMORY;
    lock = Lock((STRPTR)ARG(c, 1), ACCESS_READ);
    if (lock && Examine(lock, fib)) {
        char prot[9];
        ULONG set = (ULONG)fib->fib_Protection ^ 0x0f;
        int i;

        for (i = 0; i < 8; i++)
            prot[i] = set & (0x80 >> i) ? bits[i] : '-';
        prot[8] = ' ';
        if (fib->fib_DirEntryType > 0)
            text_add(&t, "DIR ", 4);
        else
            text_add(&t, "FILE ", 5);
        text_number(&t, fib->fib_Size);
        text_number(&t, fib->fib_NumBlocks);
        text_add(&t, prot, 9);
        text_number(&t, fib->fib_Date.ds_Days);
        text_number(&t, fib->fib_Date.ds_Minute);
        text_number(&t, fib->fib_Date.ds_Tick);
        text_add(&t, (char *)fib->fib_Comment, strlen((char *)fib->fib_Comment));
    }
    if (lock)
        UnLock(lock);
    FreeDosObject(DOS_FIB, fib);
    return ret_text(c, &t);
}

/*
 * System lists
 */

struct Walk
{
    struct Text t;
    const char *name;       /* looked for, or NULL: all names */
    char        sep;
    BOOL        first;
    ULONG       found;      /* address of the entry called name */
};

/* one entry; returns TRUE when the search is over */
static BOOL walk_entry(struct Walk *w, const char *name, ULONG addr)
{
    if (w->name) {
        if (!same(name, w->name))
            return FALSE;
        w->found = addr;
        return TRUE;
    }
    if (!w->first)
        text_add(&w->t, &w->sep, 1);
    w->first = FALSE;
    text_add(&w->t, name, strlen(name));
    return FALSE;
}

static void walk_exec(struct Walk *w, struct List *list)
{
    struct Node *n;

    Forbid();
    for (n = list->lh_Head; n->ln_Succ; n = n->ln_Succ)
        if (walk_entry(w, n->ln_Name ? n->ln_Name : "", (ULONG)n))
            break;
    Permit();
}

/* the names of the DOS list are shown, and compared, in upper case */
static void walk_dos(struct Walk *w, ULONG flags)
{
    struct DosList *dl = LockDosList(flags | LDF_READ);
    char name[256];

    while ((dl = NextDosEntry(dl, flags))) {
        const UBYTE *b = (const UBYTE *)BADDR(dl->dol_Name);
        int i, n = b ? b[0] : 0;

        for (i = 0; i < n; i++)
            name[i] = upper(b[i + 1]);
        name[n] = 0;
        if (walk_entry(w, name, (ULONG)dl))
            break;
    }
    UnLockDosList(flags | LDF_READ);
}

static LONG fn_showlist(struct Call *c)
{
    struct Walk w = { { NULL, 0, 0, FALSE }, (const char *)ARG(c, 2), separator(ARG(c, 3)), TRUE, 0 };
    BOOL address = FALSE;

    if (ARG(c, 4)) {
        if (upper(ARG(c, 4)[0]) != 'A')
            return E_ARGUMENT;
        address = TRUE;
    }
    switch (upper(ARG(c, 1)[0])) {
    case 'A': walk_dos(&w, LDF_ASSIGNS);                             break;
    case 'D': walk_exec(&w, &SysBase->DeviceList);                   break;
    case 'H': walk_dos(&w, LDF_DEVICES);                             break;
    case 'I': walk_exec(&w, &SysBase->IntrList);                     break;
    case 'L': walk_exec(&w, &SysBase->LibList);                      break;
    case 'M': walk_exec(&w, &SysBase->MemList);                      break;
    case 'P': walk_exec(&w, &SysBase->PortList);                     break;
    case 'R': walk_exec(&w, &SysBase->ResourceList);                 break;
    case 'S': walk_exec(&w, (struct List *)&SysBase->SemaphoreList); break;
    case 'T': walk_exec(&w, &SysBase->TaskReady);                    break;
    case 'V': walk_dos(&w, LDF_VOLUMES);                             break;
    case 'W': walk_exec(&w, &SysBase->TaskWait);                     break;
    default:
        return E_ARGUMENT;
    }
    if (!w.name)
        return ret_text(c, &w.t);
    return address ? ret_ptr(c, w.found) : ret_number(c, w.found ? 1 : 0);
}

/*
 * Message ports and packets
 */

/* the caller's own port of this name */
static struct LxaRexxPort *own_port(UBYTE *name)
{
    struct LxaRexxPort *rp = NULL;
    struct Task *me = FindTask(NULL);
    struct Node *n;

    Forbid();
    for (n = SysBase->PortList.lh_Head; n->ln_Succ; n = n->ln_Succ) {
        rp = lxa_rexxport(n);
        if (rp && rp->rp_Port.mp_SigTask == me && same(rp->rp_Name, (char *)name))
            break;
        rp = NULL;
    }
    Permit();
    return rp;
}

static LONG fn_openport(struct Call *c)
{
    UBYTE *name = ARG(c, 1);
    struct LxaRexxPort *rp;
    ULONG len, size, i;
    BYTE sig;
    BOOL taken;

    len = LengthArgstring(name);
    size = sizeof(struct LxaRexxPort) + len;
    rp = AllocMem(size, MEMF_PUBLIC | MEMF_CLEAR);
    if (!rp)
        return E_MEMORY;
    sig = AllocSignal(-1);
    if (sig == -1) {
        FreeMem(rp, size);
        return ret_number(c, 0);
    }
    for (i = 0; i < len; i++)
        rp->rp_Name[i] = name[i];
    rp->rp_Magic = LXA_REXXPORT_MAGIC;
    rp->rp_Size = size;
    rp->rp_Taken.mlh_Head = (struct MinNode *)&rp->rp_Taken.mlh_Tail;
    rp->rp_Taken.mlh_TailPred = (struct MinNode *)&rp->rp_Taken.mlh_Head;
    rp->rp_Port.mp_Node.ln_Type = NT_MSGPORT;
    rp->rp_Port.mp_Node.ln_Name = rp->rp_Name;
    rp->rp_Port.mp_Flags = PA_SIGNAL;
    rp->rp_Port.mp_SigBit = sig;
    rp->rp_Port.mp_SigTask = FindTask(NULL);

    Forbid();
    taken = FindPort((STRPTR)rp->rp_Name) != NULL;
    if (!taken)
        AddPort(&rp->rp_Port);
    Permit();
    if (taken) {
        FreeSignal(sig);
        FreeMem(rp, size);
    }
    return ret_number(c, taken ? 0 : 1);
}

static LONG fn_closeport(struct Call *c)
{
    struct LxaRexxPort *rp;

    rp = own_port(ARG(c, 1));
    if (rp)
        lxa_rexxport_close(rp);
    return ret_number(c, rp ? 1 : 0);
}

/* 1: a packet is there, 0: woken without one (Ctrl-C, HI) */
static LONG fn_waitpkt(struct Call *c)
{
    struct LxaRexxPort *rp = own_port(ARG(c, 1));
    struct Node *head;

    if (!rp)
        return E_ARGUMENT;
    head = rp->rp_Port.mp_MsgList.lh_Head;
    if (!head->ln_Succ) {
        ULONG got = Wait((1UL << rp->rp_Port.mp_SigBit) | SIGBREAKF_CTRL_C);

        if (got & SIGBREAKF_CTRL_C)     /* the interpreter looks at it */
            SetSignal(SIGBREAKF_CTRL_C, SIGBREAKF_CTRL_C);
        head = rp->rp_Port.mp_MsgList.lh_Head;
    }
    return ret_number(c, head->ln_Succ ? 1 : 0);
}

static LONG fn_getpkt(struct Call *c)
{
    struct LxaRexxPort *rp = own_port(ARG(c, 1));
    struct Message *m;

    if (!rp)
        return E_ARGUMENT;
    m = GetMsg(&rp->rp_Port);
    if (m)
        AddTail((struct List *)&rp->rp_Taken, &m->mn_Node);
    return ret_ptr(c, (ULONG)m);
}

/* a packet argument; as on 3.1 its name ("REXX" or not) does not matter */
static struct RexxMsg *get_packet(UBYTE *arg)
{
    ULONG addr;

    if (!get_ptr(arg, &addr) || !addr || (addr & 1))
        return NULL;
    return (struct RexxMsg *)addr;
}

/* take a packet off the list of its port; FALSE: it has been answered */
static BOOL release_packet(struct RexxMsg *rm)
{
    struct Task *me = FindTask(NULL);
    struct Node *n, *m;
    BOOL found = FALSE;

    Forbid();
    for (n = SysBase->PortList.lh_Head; n->ln_Succ && !found; n = n->ln_Succ) {
        struct LxaRexxPort *rp = lxa_rexxport(n);

        if (!rp || rp->rp_Port.mp_SigTask != me)
            continue;
        for (m = (struct Node *)rp->rp_Taken.mlh_Head; m->ln_Succ; m = m->ln_Succ)
            if (m == &rm->rm_Node.mn_Node) {
                Remove(m);
                found = TRUE;
                break;
            }
    }
    Permit();
    /* from a port of another function library */
    return found || rm->rm_Node.mn_Node.ln_Type == NT_MESSAGE;
}

static LONG fn_getarg(struct Call *c)
{
    struct RexxMsg *rm = get_packet(ARG(c, 1));
    LONG n = 0;

    if (!rm || (ARG(c, 2) && (!get_number(ARG(c, 2), &n) || n < 0)))
        return E_ARGUMENT;
    if (n > MAXRMARG || !rm->rm_Args[n])
        return ret_string(c, "", 0);
    return ret_string(c, rm->rm_Args[n], LengthArgstring((UBYTE *)rm->rm_Args[n]));
}

static LONG fn_typepkt(struct Call *c)
{
    struct RexxMsg *rm = get_packet(ARG(c, 1));

    if (!rm)
        return E_ARGUMENT;
    if (!ARG(c, 2))
        return ret_ptr(c, rm->rm_Action);
    switch (upper(ARG(c, 2)[0])) {
    case 'A': return ret_number(c, rm->rm_Action & RXARGMASK);
    case 'C': return ret_number(c, (rm->rm_Action & RXCODEMASK) == RXCOMM);
    case 'F': return ret_number(c, (rm->rm_Action & RXCODEMASK) == RXFUNC);
    }
    return E_ARGUMENT;
}

static LONG fn_reply(struct Call *c)
{
    struct RexxMsg *rm = get_packet(ARG(c, 1));
    LONG rc = 0;

    if (!rm || (ARG(c, 2) && (!get_number(ARG(c, 2), &rc) || rc < 0)))
        return E_ARGUMENT;
    if (release_packet(rm)) {
        rm->rm_Result1 = rc;
        rm->rm_Result2 = 0;
        if (rc == 0 && ARG(c, 3) && (rm->rm_Action & RXFF_RESULT))
            rm->rm_Result2 = (LONG)CreateArgstring((STRPTR)ARG(c, 3), LengthArgstring(ARG(c, 3)));
        ReplyMsg(&rm->rm_Node);
    }
    return ret_number(c, 1);
}

static LONG fn_forward(struct Call *c)
{
    struct RexxMsg *rm = get_packet(ARG(c, 1));
    struct MsgPort *port;

    if (!rm)
        return E_ARGUMENT;
    Forbid();
    port = FindPort((STRPTR)ARG(c, 2));
    if (port && release_packet(rm))
        PutMsg(port, &rm->rm_Node);
    else
        port = NULL;
    Permit();
    return ret_number(c, port ? 1 : 0);
}

/*
 * The query entry
 */

struct Function
{
    const char *name;
    LONG      (*fn)(struct Call *c);
    UBYTE       min, max;       /* number of arguments */
};

static const struct Function g_functions[] =
{
    { "ALLOCMEM",  fn_allocmem,  1, 2 },
    { "BADDR",     fn_baddr,     1, 1 },
    { "CLOSEPORT", fn_closeport, 1, 1 },
    { "DELAY",     fn_delay,     1, 1 },
    { "DELETE",    fn_delete,    1, 1 },
    { "FORBID",    fn_forbid,    0, 0 },
    { "FORWARD",   fn_forward,   2, 2 },
    { "FREEMEM",   fn_freemem,   2, 2 },
    { "GETARG",    fn_getarg,    1, 2 },
    { "GETPKT",    fn_getpkt,    1, 1 },
    { "MAKEDIR",   fn_makedir,   1, 1 },
    { "NEXT",      fn_next,      1, 2 },
    { "NULL",      fn_null,      0, 0 },
    { "OFFSET",    fn_offset,    2, 2 },
    { "OPENPORT",  fn_openport,  1, 1 },
    { "PERMIT",    fn_permit,    0, 0 },
    { "RENAME",    fn_rename,    2, 2 },
    { "REPLY",     fn_reply,     1, 3 },
    { "SHOWDIR",   fn_showdir,   1, 3 },
    { "SHOWLIST",  fn_showlist,  1, 4 },
    { "STATEF",    fn_statef,    1, 1 },
    { "TYPEPKT",   fn_typepkt,   1, 2 },
    { "WAITPKT",   fn_waitpkt,   1, 1 },
};

LONG __g_lxa_rexxsupport_Dispatch ( register struct RexxMsg *msg    __asm("a0"),
                                    register UBYTE         **result __asm("a1"))
{
    struct Call c = { msg, 0, NULL };
    LONG err = E_NOTFOUND;
    ULONG i;
    int n;

    *result = NULL;
    if (!msg || !msg->rm_Args[0])
        return E_NOTFOUND;
    c.argc = msg->rm_Action & RXARGMASK;
    for (i = 0; i < sizeof(g_functions) / sizeof(g_functions[0]); i++) {
        if (!same(g_functions[i].name, (const char *)msg->rm_Args[0]))
            continue;
        if (c.argc < g_functions[i].min || c.argc > g_functions[i].max)
            return E_ARGCOUNT;
        for (n = 1; n <= g_functions[i].min; n++)
            if (!ARG(&c, n))
                return E_ARGCOUNT;      /* a required argument left out */
        err = g_functions[i].fn(&c);
        break;
    }
    *result = c.result;
    return err;
}

/* A0: RexxMsg -> D0: error, A0: result */
void _rexxsupport_Query ( void );
__asm__ (
"       .text                                   \n"
"       .even                                   \n"
"       .globl  __rexxsupport_Query             \n"
"__rexxsupport_Query:                           \n"
"       clr.l   -(sp)                           \n"
"       move.l  sp,a1                           \n"
"       jsr     ___g_lxa_rexxsupport_Dispatch   \n"
"       move.l  (sp)+,a0                        \n"
"       rts                                     \n"
);

/*
 * Library structure
 */

struct Library * __g_lxa_rexxsupport_InitLib ( register struct Library   *libbase __asm("d0"),
                                           register BPTR              seglist __asm("a0"),
                                           register struct ExecBase  *sysb __asm("a6"))
{
    SysBase = sysb;
    DOSBase = (struct DosLibrary *)OpenLibrary((CONST_STRPTR)"dos.library", 36);
    RexxSysBase = (struct RxsLib *)OpenLibrary((CONST_STRPTR)"rexxsyslib.library", 36);
    if (!DOSBase || !RexxSysBase)
        return NULL;
    return libbase;
}

BPTR __g_lxa_rexxsupport_ExpungeLib ( register struct Library *libbase __asm("a6") )
{
    return 0;
}

struct Library * __g_lxa_rexxsupport_OpenLib ( register struct Library *libbase __asm("a6") )
{
    libbase->lib_OpenCnt++;
    libbase->lib_Flags &= ~LIBF_DELEXP;
    return libbase;
}

BPTR __g_lxa_rexxsupport_CloseLib ( register struct Library *libbase __asm("a6") )
{
    libbase->lib_OpenCnt--;
    return 0;
}

ULONG __g_lxa_rexxsupport_ExtFuncLib ( void )
{
    return 0;
}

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

extern APTR __g_lxa_rexxsupport_FuncTab [];
extern struct MyDataInit __g_lxa_rexxsupport_DataTab;
extern struct InitTable __g_lxa_rexxsupport_InitTab;
extern APTR __g_lxa_rexxsupport_EndResident;

static struct Resident __aligned ROMTag =
{
    RTC_MATCHWORD,
    &ROMTag,
    &__g_lxa_rexxsupport_EndResident,
    RTF_AUTOINIT,
    VERSION,
    NT_LIBRARY,
    0,
    &_g_rexxsupport_ExLibName[0],
    &_g_rexxsupport_ExLibID[0],
    &__g_lxa_rexxsupport_InitTab
};

APTR __g_lxa_rexxsupport_EndResident;
struct Resident *__lxa_rexxsupport_ROMTag = &ROMTag;

struct InitTable __g_lxa_rexxsupport_InitTab =
{
    (ULONG)               SUPPORT_POSSIZE,
    (APTR              *) &__g_lxa_rexxsupport_FuncTab[0],
    (APTR)                &__g_lxa_rexxsupport_DataTab,
    (APTR)                __g_lxa_rexxsupport_InitLib
};

APTR __g_lxa_rexxsupport_FuncTab [] =
{
    __g_lxa_rexxsupport_OpenLib,
    __g_lxa_rexxsupport_CloseLib,
    __g_lxa_rexxsupport_ExpungeLib,
    __g_lxa_rexxsupport_ExtFuncLib,
    _rexxsupport_Query,
    (APTR) ((LONG)-1)
};

struct MyDataInit __g_lxa_rexxsupport_DataTab =
{
    /* ln_Type      */ INITBYTE(OFFSET(Node,         ln_Type),      NT_LIBRARY),
    /* ln_Name      */ 0x80, (UBYTE) (ULONG) OFFSET(Node,    ln_Name), (ULONG) &_g_rexxsupport_ExLibName[0],
    /* lib_Flags    */ INITBYTE(OFFSET(Library,      lib_Flags),    LIBF_SUMUSED|LIBF_CHANGED),
    /* lib_Version  */ INITWORD(OFFSET(Library,      lib_Version),  VERSION),
    /* lib_Revision */ INITWORD(OFFSET(Library,      lib_Revision), REVISION),
    /* lib_IdString */ 0x80, (UBYTE) (ULONG) OFFSET(Library, lib_IdString), (ULONG) &_g_rexxsupport_ExLibID[0],
    (ULONG) 0
};
