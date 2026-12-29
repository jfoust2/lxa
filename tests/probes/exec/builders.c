/*
 * Probe: InitStruct(), MakeFunctions(), MakeLibrary(), AddDevice() and
 * friends, Enqueue() order, Cause() order, AddIntServer() chains, and
 * libraries' open counts and checksums.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/libraries.h>
#include <exec/devices.h>
#include <exec/interrupts.h>
#include <exec/execbase.h>
#include <exec/initializers.h>
#include <exec/io.h>
#include <exec/errors.h>
#include <hardware/intbits.h>
#include <clib/exec_protos.h>
#include <inline/exec.h>
#include "probe.h"

extern struct ExecBase *SysBase;

static UBYTE mem[96];

static void dump(const char *t, const UBYTE *p, int n)
{
    static const char hx[] = "0123456789abcdef";
    int i;

    probe_s(t);
    probe_ch(':');
    for (i = 0; i < n; i++) {
        if (!(i & 3))
            probe_ch(' ');
        probe_ch(hx[p[i] >> 4]);
        probe_ch(hx[p[i] & 15]);
    }
    probe_ch('\n');
}

static void v(const char *t, LONG x)
{
    probe_s(t);
    probe_s(" = ");
    probe_dec(x);
    probe_ch('\n');
}

static void clear(void)
{
    int i;

    for (i = 0; i < sizeof mem; i++)
        mem[i] = 0xee;
}

/* every command form of InitStruct() */
static const UWORD t_copy[] = {
    0xa002, 0x1100,                         /* offset 2, byte, copy 1 */
    0
};
static const UWORD t_forms[] = {
    0x0001, 0x1111, 0x1111, 0x2222, 0x2222,     /* next, long, copy 2 */
    0x1002, 0x3333, 0x4444, 0x5555,             /* next, word, copy 3 */
    0x2003, 0x6677, 0x8899,                     /* next, byte, copy 4 */
    0x4002, 0xaaaa, 0xbbbb,                     /* next, long, repeat 3 */
    0x5001, 0xcccc,                             /* next, word, repeat 2 */
    0x6003, 0xdd00,                             /* next, byte, repeat 4 */
    0x9040, 0x0123,                             /* offset 0x40, word, copy 1 */
    0xe048, 0x5a00,                             /* offset 0x48, byte, repeat 1 */
    0xd150, 0x7788,                             /* offset 0x50, word, repeat 2 */
    0
};

static ULONG f0(void) { return 100; }
static ULONG f1(void) { return 101; }
static ULONG f2(void) { return 102; }
static struct Library *ini_lib, *ini_a6x;
static ULONG ini_seg;
static struct Library *initf(register struct Library *l __asm("d0"), register ULONG seg __asm("a0"),
                             register struct Library *sb __asm("a6"))
{
    ini_lib = l;
    ini_seg = seg;
    ini_a6x = sb;
    return l;
}
static struct Library *initfail(register struct Library *l __asm("d0"))
{
    return NULL;
}

static char order[40];
static volatile int norder;
static void note(register char *d __asm("a1"))
{
    if (norder < 39)
        order[norder++] = *d;
}

static int stopat;
static ULONG server(register char *d __asm("a1"))
{
    if (norder < 39)
        order[norder++] = *d;
    return *d == stopat;            /* Z clear ends the chain */
}

static void what(const char *t)
{
    order[norder] = 0;
    probe_s(t);
    probe_s(": ");
    probe_s(order);
    probe_ch('\n');
    norder = 0;
}

int main(void)
{
    static const APTR funcs[] = { (APTR)f0, (APTR)f1, (APTR)f2, (APTR)-1 };
    struct Library *l;
    struct List li;
    struct Node nd[6];
    static struct Interrupt in[6];
    static const BYTE pri[6] = { 0, 5, 0, -3, 5, 127 };
    static char nm[6][2] = { "a", "b", "c", "d", "e", "f" };
    struct IOStdReq io;
    struct MsgPort *mp;
    struct Node *n;
    int i;

    clear();
    InitStruct(t_forms, mem, 0);
    dump("InitStruct forms", mem, 96);
    clear();
    InitStruct(t_forms, mem, 20);
    dump("InitStruct clear 20", mem, 32);
    clear();
    InitStruct(t_copy, mem, 3);
    dump("InitStruct odd size", mem, 16);

    clear();
    MakeFunctions(mem + 48, (APTR)funcs, NULL);
    v("first is jmp", *(UWORD *)(mem + 42) == 0x4ef9 && *(APTR *)(mem + 44) == (APTR)f0);
    v("third is jmp", *(UWORD *)(mem + 30) == 0x4ef9 && *(APTR *)(mem + 32) == (APTR)f2);
    {
        static const WORD rel[] = { 10, 20, -1 };

        MakeFunctions(mem + 48, (APTR)rel, (ULONG)mem);
        v("first at +10", *(APTR *)(mem + 44) == (APTR)(mem + 10));
        v("second at +20", *(APTR *)(mem + 38) == (APTR)(mem + 20));
    }

    l = MakeLibrary((APTR)funcs, NULL, (APTR)initf, sizeof(struct Library) + 5, 0x1234);
    v("MakeLibrary", l != NULL);
    v("init got the library", ini_lib == l);
    v("init got the segment", ini_seg == 0x1234);
    v("init got SysBase", ini_a6x == (struct Library *)SysBase);
    v("lib_NegSize", l->lib_NegSize);
    v("lib_PosSize", l->lib_PosSize);
    v("ln_Type", l->lib_Node.ln_Type);
    v("lib_Flags", l->lib_Flags);
    v("lib_Sum", l->lib_Sum);
    l->lib_Node.ln_Name = "probe.library";
    l->lib_Node.ln_Type = NT_LIBRARY;
    l->lib_Version = 3;
    l->lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    AddLibrary(l);
    v("after AddLibrary: flags", l->lib_Flags);
    v("  sum set", l->lib_Sum != 0);
    SetFunction(l, -6, (APTR)f2);
    v("after SetFunction: flags", l->lib_Flags);
    SumLibrary(l);
    v("after SumLibrary: flags", l->lib_Flags);
    v("FindName", FindName(&SysBase->LibList, "probe.library") == (struct Node *)l);
    Remove(&l->lib_Node);
    FreeMem((UBYTE *)l - l->lib_NegSize, l->lib_NegSize + l->lib_PosSize);
    l = MakeLibrary((APTR)funcs, NULL, (APTR)initfail, sizeof(struct Library), 0);
    v("MakeLibrary with a failing init", (LONG)l);

    mp = CreateMsgPort();
    for (i = 0; i < sizeof io; i++)
        ((UBYTE *)&io)[i] = 0;
    io.io_Message.mn_ReplyPort = mp;
    io.io_Device = (struct Device *)5;
    io.io_Unit = (struct Unit *)6;
    v("OpenDevice of nothing", OpenDevice("probe-nosuch.device", 0, (struct IORequest *)&io, 0));
    v("  io_Error", io.io_Error);
    v("  io_Device", (LONG)io.io_Device);
    v("  io_Unit", (LONG)io.io_Unit);
    v("OpenDevice bad unit", OpenDevice("trackdisk.device", 77, (struct IORequest *)&io, 0));
    v("  io_Error", io.io_Error);
    v("  io_Device", (LONG)io.io_Device);
    DeleteMsgPort(mp);

    li.lh_Head = (struct Node *)&li.lh_Tail;
    li.lh_Tail = NULL;
    li.lh_TailPred = (struct Node *)&li.lh_Head;
    for (i = 0; i < 6; i++) {
        nd[i].ln_Pri = pri[i];
        nd[i].ln_Name = nm[i];
        Enqueue(&li, &nd[i]);
    }
    for (n = li.lh_Head; n->ln_Succ; n = n->ln_Succ)
        order[norder++] = n->ln_Name[0];
    what("Enqueue");
    Insert(&li, &nd[3], &nd[1]);
    Remove(&nd[3]);
    v("RemHead", RemHead(&li) == &nd[5]);
    v("RemTail", RemTail(&li) == &nd[2]);

    /* software interrupts have five priorities */
    {
        static const BYTE sp[6] = { 0, 32, -32, 16, -16, 0 };

        for (i = 0; i < 6; i++) {
            in[i].is_Node.ln_Pri = sp[i];
            in[i].is_Data = nm[i];
            in[i].is_Code = (VOID (*)())note;
        }
        Disable();
        for (i = 0; i < 6; i++)
            Cause(&in[i]);
        Cause(&in[0]);
        v("ln_Type of a waiting one", in[0].is_Node.ln_Type);
        Enable();
        v("ln_Type afterwards", in[0].is_Node.ln_Type);
        what("Cause");
    }
    for (i = 0; i < 4; i++) {
        in[i].is_Node.ln_Type = NT_INTERRUPT;
        in[i].is_Node.ln_Pri = pri[i];
        in[i].is_Node.ln_Name = "probe";
        in[i].is_Data = nm[i];
        in[i].is_Code = (VOID (*)())server;
    }
    Disable();
    for (i = 0; i < 4; i++)
        AddIntServer(INTB_VERTB, &in[i]);
    Enable();
    norder = 0;
    while (norder < 4)
        ;
    for (i = 0; i < 4; i++)
        RemIntServer(INTB_VERTB, &in[i]);
    norder = 4;
    what("AddIntServer order");
    return 0;
}
