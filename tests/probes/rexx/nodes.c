/*
 * Probe: lists of resource nodes, clips, public ports, memory and the
 * buffered files of rexxsyslib.library (AddRsrcNode ... StackF).  Output
 * compared with AmigaOS 3.1.
 */
#include <dos/dosextens.h>
#include <rexx/rexxio.h>
#include "rexxprobe.h"
#include "rxcall.h"

static struct List list;

static void show_node(const char *label, struct RexxRsrc *n)
{
    probe_s(label);
    if (!n) {
        probe_s(" NULL\n");
        return;
    }
    probe_s(" type ");
    probe_dec(n->rr_Node.ln_Type);
    probe_s(" pri ");
    probe_dec(n->rr_Node.ln_Pri);
    probe_s(" name ");
    probe_s(n->rr_Node.ln_Name ? n->rr_Node.ln_Name : "(NULL)");
    probe_s(n->rr_Node.ln_Name == (char *)n + n->rr_Size - str_len(n->rr_Node.ln_Name) - 1 ? " at the end" : " elsewhere");
    probe_s(" func ");
    probe_dec(n->rr_Func);
    probe_s(n->rr_Base ? " base" : " no base");
    probe_s(" size ");
    probe_dec(n->rr_Size);
    probe_s(" args ");
    probe_dec(n->rr_Arg1 > 0xffff || n->rr_Arg1 < -0xffff ? 99999 : n->rr_Arg1);
    probe_ch(' ');
    probe_dec(n->rr_Arg2 > 0xffff || n->rr_Arg2 < -0xffff ? 99999 : n->rr_Arg2);
    probe_ch('\n');
}

static void show_list(const char *label, struct List *l)
{
    struct Node *n;
    probe_s(label);
    probe_ch(':');
    for (n = l->lh_Head; n->ln_Succ; n = n->ln_Succ) {
        probe_ch(' ');
        probe_s(n->ln_Name ? n->ln_Name : "(NULL)");
    }
    probe_ch('\n');
}

static void io(const char *label, struct IoBuff *b)
{
    probe_s(label);
    if (!b) {
        probe_s(" NULL\n");
        return;
    }
    probe_s(" ptr ");
    probe_dec(b->iobRpt ? (LONG)b->iobRpt - (LONG)b->iobArea : -1);
    probe_s(" left ");
    probe_dec(b->iobRct);
    probe_s(" size ");
    probe_dec(b->iobBct);
    probe_s(b->iobDFH ? " file" : " no file");
    probe_s(b->iobLock ? " lock\n" : " no lock\n");
}

static void rd(const char *name, LONG lvo, APTR f, int n)
{
    static char b[400];
    LONG r;
    int i;

    for (i = 0; i < 400; i++)
        b[i] = '#';
    r = rx(lvo, f, b, n, 0);
    probe_s(name);
    probe_ch(' ');
    probe_dec(n);
    probe_s(" = ");
    probe_dec(r);
    if (lvo == L_ReadStr)
        P_BOOL(" A1 == buffer", O_A1 == (ULONG)b);
    else
        probe_ch('\n');
    probe_s("    [");
    for (i = 0; i < 20; i++)
        probe_ch(b[i] == '\n' ? '/' : b[i] ? b[i] : '0');
    probe_s("]\n");
}

static void step(const char *s)
{
    probe_s(s);
}

int main(void)
{
    static char mem[40];
    struct RexxRsrc *a, *b;
    struct MsgPort port, *pp;
    struct IoBuff *f;
    int i;

    RexxSysBase = (struct RxsLib *)OpenLibrary((STRPTR)"rexxsyslib.library", 0);
    if (!RexxSysBase)
        return 20;

    P_SECTION("memory");
    for (i = 0; i < 40; i++)
        mem[i] = '#';
    rx(L_ClearMem, mem + 4, 0, 16, 0);
    p_hexbuf("ClearMem 16 ", (UBYTE *)mem, 24);
    for (i = 0; i < 40; i++)
        mem[i] = '#';
    rx(L_ClearMem, mem + 4, 0, 6, 0);
    p_hexbuf("ClearMem 6 ", (UBYTE *)mem, 24);

    P_SECTION("lists");
    for (i = 0; i < 14; i++)
        ((UBYTE *)&list)[i] = 0xff;
    rx(L_InitList, &list, 0, 0, 0);
    P_BOOL("empty", list.lh_Head == (struct Node *)&list.lh_Tail && !list.lh_Tail && list.lh_TailPred == (struct Node *)&list);
    P_LONG("type", list.lh_Type);
    a = (struct RexxRsrc *)rx(L_AddRsrcNode, &list, "one", sizeof(struct RexxRsrc), 0);
    P_BOOL("A0 == D0", O_A0 == O_D0);
    show_node("one", a);
    b = (struct RexxRsrc *)rx(L_AddRsrcNode, &list, "two", 100, 0);
    show_node("two", b);
    show_node("none", (struct RexxRsrc *)rx(L_AddRsrcNode, &list, 0, 40, 0));
    show_node("one again", (struct RexxRsrc *)rx(L_AddRsrcNode, &list, "one", 33, 0));
    show_list("list", &list);
    show_node("find two", (struct RexxRsrc *)rx(L_FindRsrcNode, &list, "two", 0, 0));
    P_BOOL("A0 == D0", O_A0 == O_D0);
    show_node("find TWO", (struct RexxRsrc *)rx(L_FindRsrcNode, &list, "TWO", 0, 0));
    show_node("find none", (struct RexxRsrc *)rx(L_FindRsrcNode, &list, "nix", 0, 0));
    b->rr_Node.ln_Type = 5;
    show_node("find two type 5", (struct RexxRsrc *)rx(L_FindRsrcNode, &list, "two", 5, 0));
    /* 3.1 does not come back when only nodes of another type have the name */
    show_node("find two type 0", (struct RexxRsrc *)rx(L_FindRsrcNode, &list, "two", 0, 0));
    rx(L_RemRsrcNode, b, b, 0, 0);
    show_list("removed", &list);
    rx(L_RemRsrcList, &list, 0, 0, 0);
    show_list("all removed", &list);

    P_SECTION("clips");
    a = (struct RexxRsrc *)rx(L_AddClipNode, &list, "clip", 7, "value\0x");
    show_node("clip", a);
    if (a && a->rr_Arg1) {
        P_ARGSTR("clip value", (UBYTE *)a->rr_Arg1);
    }
    a = (struct RexxRsrc *)rx(L_AddClipNode, &list, "clip2", 0, "");
    show_node("clip2", a);
    P_ARGSTR("names ' '", (UBYTE *)(b = (struct RexxRsrc *)rx(L_ListNames, &list, 0, ' ', 0)));
    DeleteArgstring((UBYTE *)b);
    P_ARGSTR("names ','", (UBYTE *)(b = (struct RexxRsrc *)rx(L_ListNames, &list, 0, ',', 0)));
    DeleteArgstring((UBYTE *)b);
    rx(L_RemClipNode, a, a, 0, 0);
    show_list("clip2 removed", &list);
    rx(L_RemRsrcList, &list, 0, 0, 0);
    show_list("all removed", &list);
    P_ARGSTR("names, none", (UBYTE *)(b = (struct RexxRsrc *)rx(L_ListNames, &list, 0, ' ', 0)));
    if (b)
        DeleteArgstring((UBYTE *)b);

    P_SECTION("ports");
    for (i = 0; i < (int)sizeof(port); i++)
        ((UBYTE *)&port)[i] = 0xee;
    i = rx(L_InitPort, &port, "rxp.port", 0, 0);
    P_BOOL("signal == mp_SigBit", i == port.mp_SigBit);
    P_BOOL("signal > 15", i > 15);
    P_BOOL("A1 == port", O_A1 == (ULONG)&port);
    P_LONG("type", port.mp_Node.ln_Type);
    P_LONG("pri", port.mp_Node.ln_Pri);
    P_LONG("flags", port.mp_Flags);
    P_BOOL("name", port.mp_Node.ln_Name && str_eq(port.mp_Node.ln_Name, "rxp.port"));
    P_BOOL("task", port.mp_SigTask == FindTask(NULL));
    P_BOOL("messages empty", port.mp_MsgList.lh_Head == (struct Node *)&port.mp_MsgList.lh_Tail);
    P_BOOL("public", find_port("rxp.port") != NULL);
    rx(L_FreePort, &port, 0, 0, 0);
    P_LONG("freed: type", port.mp_Node.ln_Type);
    P_LONG("freed: sigbit", port.mp_SigBit);
    P_BOOL("freed: task", port.mp_SigTask == FindTask(NULL));
    a = (struct RexxRsrc *)rx(L_OpenPublicPort, &list, "rxp.pub", 0, 0);
    show_node("public port", a);
    pp = find_port("rxp.pub");
    P_BOOL("found", pp != NULL);
    P_BOOL("is the node's", pp == &((struct RexxMsgPort *)a)->rmp_Port);
    if (pp) {
        P_LONG("pri", pp->mp_Node.ln_Pri);
        P_BOOL("same name", pp->mp_Node.ln_Name == a->rr_Node.ln_Name);
    }
    P_NULL("again", (APTR)rx(L_OpenPublicPort, &list, "rxp.pub", 0, 0));
    show_list("list", &list);
    rx(L_ClosePublicPort, a, a, 0, 0);
    show_list("closed", &list);
    P_BOOL("found", find_port("rxp.pub") != NULL);

    P_SECTION("files");
    write_file("RAM:rxf", "first line\nsecond\n\nlast");
    P_LONG("ExistF", rx(L_ExistF, "RAM:rxf", 0, 0, 0) != 0);
    P_LONG("ExistF none", rx(L_ExistF, "RAM:rxnone", 0, 0, 0));
    f = (struct IoBuff *)rx(L_OpenF, &list, "RAM:rxf", RXIO_READ, "log");
    show_node("open", (struct RexxRsrc *)f);
    io("  ", f);
    rd("ReadStr", L_ReadStr, f, 0);
    rd("ReadStr", L_ReadStr, f, 4);
    rd("ReadStr", L_ReadStr, f, 50);
    io("  ", f);
    rd("ReadF", L_ReadF, f, 3);
    P_LONG("SeekF +1", rx(L_SeekF, f, 0, 1, RXIO_CURR));
    for (i = 0; i < 5; i++)
        rd("ReadStr", L_ReadStr, f, 50);
    rd("ReadStr", L_ReadStr, f, 50);
    rd("ReadF", L_ReadF, f, 5);
    P_LONG("SeekF begin", rx(L_SeekF, f, 0, 6, RXIO_BEGIN));
    rd("ReadF", L_ReadF, f, 30);
    P_LONG("SeekF end", rx(L_SeekF, f, 0, -4, RXIO_END));
    rd("ReadF", L_ReadF, f, 4);
    P_LONG("WriteF, read only", rx(L_WriteF, f, "x", 1, 0));
    P_LONG("CloseF", rx(L_CloseF, f, 0, 0, 0));
    show_list("list", &list);
    step("write\n");
    f = (struct IoBuff *)rx(L_OpenF, &list, "RAM:rxg", RXIO_WRITE, 0);
    show_node("open", (struct RexxRsrc *)f);
    io("  ", f);
    P_LONG("WriteF 5", rx(L_WriteF, f, "hello", 5, 0));
    P_LONG("WriteF 0", rx(L_WriteF, f, "", 0, 0));
    io("  ", f);
    P_LONG("SeekF begin", rx(L_SeekF, f, 0, 1, RXIO_BEGIN));
    rd("ReadF", L_ReadF, f, 2);
    P_LONG("WriteF 1", rx(L_WriteF, f, "J", 1, 0));
    P_LONG("CloseF", rx(L_CloseF, f, 0, 0, 0));
    P_FILE("file", "RAM:rxg");
    f = (struct IoBuff *)rx(L_OpenF, &list, "RAM:rxg", RXIO_APPEND, "g");
    io("append", f);
    P_LONG("WriteF 4", rx(L_WriteF, f, "more", 4, 0));
    P_LONG("CloseF", rx(L_CloseF, f, 0, 0, 0));
    P_FILE("file", "RAM:rxg");
    P_NULL("read, none", (APTR)rx(L_OpenF, &list, "RAM:rxnone", RXIO_READ, "n"));
    P_NULL("append, none", (APTR)rx(L_OpenF, &list, "RAM:rxnone", RXIO_APPEND, "n"));
    show_list("list", &list);
    write_file("RAM:rxl", "");
    {
        BPTR h = Open((STRPTR)"RAM:rxl", MODE_NEWFILE);
        for (i = 0; i < 300; i++)
            Write(h, "abcdefghi" + i % 9, 1);
        Write(h, "\nend\n", 5);
        Close(h);
    }
    f = (struct IoBuff *)rx(L_OpenF, &list, "RAM:rxl", RXIO_READ, "l");
    rd("ReadStr long", L_ReadStr, f, 350);
    rd("ReadStr long", L_ReadStr, f, 300);
    rd("ReadStr long", L_ReadStr, f, 100);
    rd("ReadStr long", L_ReadStr, f, 100);
    rx(L_CloseF, f, 0, 0, 0);
    DeleteFile((STRPTR)"RAM:rxf");
    DeleteFile((STRPTR)"RAM:rxg");
    DeleteFile((STRPTR)"RAM:rxl");

    P_SECTION("packets");
    {
        struct StandardPacket *p = (struct StandardPacket *)rx(L_CreateDOSPkt, 0, 0, 0, 0);
        P_BOOL("A0 == D0", O_A0 == O_D0);
        if (p) {
            P_BOOL("name is the packet", p->sp_Msg.mn_Node.ln_Name == (char *)&p->sp_Pkt);
            P_BOOL("link is the message", p->sp_Pkt.dp_Link == &p->sp_Msg);
            P_BOOL("reply port", p->sp_Msg.mn_ReplyPort != NULL);
            P_BOOL("packet port", p->sp_Pkt.dp_Port != NULL);
            P_LONG("length", p->sp_Msg.mn_Length);
            P_LONG("type", p->sp_Msg.mn_Node.ln_Type);
            rx(L_DeleteDOSPkt, p, 0, 0, 0);
        }
    }
    step("done\n");
    CloseLibrary((struct Library *)RexxSysBase);
    return 0;
}
