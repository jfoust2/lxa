/*
 * Probe: the condition codes library functions return with.  Code written
 * in assembler (and some old compilers) branches right after the call -
 *     jsr _LVOOpen(a6)
 *     beq.s .fail
 * - so whether Z and N reflect D0 is part of the ABI in practice (AROS
 * m68kemu found the same).  For common calls of exec, dos, graphics and
 * intuition, in success and failure cases, prints whether D0 is zero or
 * negative and the N and Z flags, once with all condition codes clear and
 * once with all set before the call.
 *
 * Only calls after which real AmigaOS 3.1 sets N and Z from D0 are listed:
 * where 3.1 itself leaves unrelated flags (OpenFont, FindResident,
 * TypeOfMem, GetMsg, AttemptSemaphore, Examine, IsInteractive,
 * DoubleClick) no working program can depend on them.
 *
 * V33 calls only, so the same source runs on 1.3 (-mcrt=nix13).  The
 * flags are read with MOVE from CCR on 68010+ and MOVE from SR on 68000.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <exec/ports.h>
#include <exec/semaphores.h>
#include <devices/timer.h>
#include <dos/dos.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/text.h>
#include <intuition/intuition.h>
#include <clib/exec_protos.h>
#include <clib/dos_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include <inline/exec.h>
#include <inline/dos.h>
#include <inline/graphics.h>
#include <inline/intuition.h>
#include "probe.h"

extern struct ExecBase *SysBase;
struct GfxBase *GfxBase = NULL;
struct IntuitionBase *IntuitionBase = NULL;

/* layout known to the trampolines below */
struct R {
    ULONG d[8];         /*  0 */
    ULONG a[7];         /* 32, a[6] = library base at 56 */
    LONG lvo;           /* 60 */
    ULONG d0out;        /* 64 */
    ULONG ccr;          /* 68 */
    UWORD pad;          /* 72 */
    UWORD pre;          /* 74 */
};

void rc_ccr(struct R *r);
void rc_sr(struct R *r);

#define RC_TRAMP(name, getflags)                                          \
    "    .text\n"                                                         \
    "    .globl _" name "\n"                                              \
    "_" name ":\n"                                                        \
    "    movem.l d2-d7/a2-a6,-(sp)\n"                                     \
    "    move.l 48(sp),a0\n"                                              \
    "    move.l a0,-(sp)\n"            /* R* */                           \
    "    lea 1f(pc),a1\n"                                                 \
    "    move.l a1,-(sp)\n"            /* return address */               \
    "    move.l 56(a0),d0\n"                                              \
    "    add.l 60(a0),d0\n"                                               \
    "    move.l d0,-(sp)\n"            /* entry = base + lvo */           \
    "    move.w 74(a0),-(sp)\n"        /* preset condition codes */       \
    "    movem.l (a0),d0-d7/a0-a6\n"                                      \
    "    move.w (sp)+,ccr\n"                                              \
    "    rts\n"                        /* call the entry */               \
    "1:  " getflags "\n"               /* first thing after the call */   \
    "    move.l (sp)+,a0\n"                                               \
    "    move.l d0,64(a0)\n"                                              \
    "    and.l #0x1f,d2\n"                                                \
    "    move.l d2,68(a0)\n"                                              \
    "    movem.l (sp)+,d2-d7/a2-a6\n"                                     \
    "    rts\n"

__asm__(RC_TRAMP("rc_ccr", ".short 0x42c2") /* move.w ccr,d2 */
        RC_TRAMP("rc_sr", ".short 0x40c2")); /* move.w sr,d2 */

static int has010;
static struct R r;
static ULONG res[2][2];             /* [pass][d0, ccr] */
static int pass;

static void setup(APTR base, LONG lvo)
{
    int i;
    for (i = 0; i < 8; i++)
        r.d[i] = 0x5a5a0000 + i;
    for (i = 0; i < 6; i++)
        r.a[i] = 0;
    r.a[6] = (ULONG)base;
    r.lvo = lvo;
}

static ULONG call(void)
{
    r.pre = pass ? 0x1f : 0x00;
    if (has010)
        rc_ccr(&r);
    else
        rc_sr(&r);
    res[pass][0] = r.d0out;
    res[pass][1] = r.ccr;
    return r.d0out;
}

static void flags(ULONG ccr)
{
    probe_s((ccr & 8) ? "N" : "-");
    probe_s((ccr & 4) ? "Z" : "-");
}

static void show(const char *label)
{
    LONG d0 = (LONG)res[0][0];
    probe_s(label);
    probe_s(": d0 ");
    probe_s(d0 == 0 ? "=0" : d0 < 0 ? "<0" : ">0");
    if ((res[1][0] == 0) != (d0 == 0) || ((LONG)res[1][0] < 0) != (d0 < 0))
        probe_s(" (varies)");
    probe_s(", flags ");
    flags(res[0][1]);
    probe_s(" / ");
    flags(res[1][1]);
    probe_ch('\n');
}

/* run BODY twice (all flags clear, all set), CLEANUP after each */
#define T(label, BODY, CLEANUP)                                           \
    do {                                                                  \
        for (pass = 0; pass < 2; pass++) {                                \
            BODY;                                                         \
            (void)(CLEANUP);                                                    \
        }                                                                 \
        show(label);                                                      \
    } while (0)

#define S SysBase
#define D DOSBase
#define G GfxBase
#define I IntuitionBase

static const char tmpname[] = "RAM:retflags.tmp";
static const char tmpdir[] = "RAM:retflags.dir";

int main(void)
{
    struct MsgPort port;
    struct timerequest tr;
    struct Task *me = FindTask(NULL);
    struct FileInfoBlock *fib;
    struct RastPort rp;
    struct BitMap bm;
    struct TextFont *font;
    struct TextAttr ta = {(STRPTR)"topaz.font", 8, 0, 0};
    struct TextAttr nota = {(STRPTR)"noSuchFont.font", 8, 0, 0};
    struct NewWindow nw;
    struct Window *win;
    struct Remember *rem = NULL;
    struct IntuiText it;
    BPTR fh, lock;
    BYTE sig;
    static char buf[16];

    has010 = (SysBase->AttnFlags & AFF_68010) != 0;
    GfxBase = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 33);
    IntuitionBase = (struct IntuitionBase *)OpenLibrary((STRPTR)"intuition.library", 33);
    fib = AllocMem(sizeof(*fib), MEMF_CLEAR);
    if (!GfxBase || !IntuitionBase || !fib)
        return 20;
    DeleteFile((STRPTR)tmpname);
    DeleteFile((STRPTR)tmpdir);

    probe_s("format: call: d0 class, flags NZ with CCR 00 / 1f before the call\n");

    P_SECTION("exec");
    T("AllocMem 64", (setup(S, -198), r.d[0] = 64, r.d[1] = MEMF_PUBLIC, call()),
      FreeMem((APTR)r.d0out, 64));
    T("AllocMem huge", (setup(S, -198), r.d[0] = 0x7ff00000, r.d[1] = MEMF_PUBLIC, call()), (void)0);
    T("AvailMem", (setup(S, -216), r.d[1] = MEMF_ANY, call()), (void)0);
    T("FindTask NULL", (setup(S, -294), r.a[1] = 0, call()), (void)0);
    T("FindName found", (setup(S, -276), r.a[0] = (ULONG)&SysBase->LibList,
                         r.a[1] = (ULONG)"dos.library", call()), 0);
    T("FindName missing", (setup(S, -276), r.a[0] = (ULONG)&SysBase->LibList,
                           r.a[1] = (ULONG)"no.library", call()), 0);
    T("FindPort missing", (setup(S, -390), r.a[1] = (ULONG)"no such port", call()), (void)0);
    T("FindResident missing", (setup(S, -96), r.a[1] = (ULONG)"no.library", call()), (void)0);
    T("OpenLibrary dos", (setup(S, -552), r.a[1] = (ULONG)"dos.library", r.d[0] = 0, call()),
      CloseLibrary((struct Library *)r.d0out));
    T("OpenLibrary missing", (setup(S, -552), r.a[1] = (ULONG)"no.library", r.d[0] = 0, call()), (void)0);
    T("OpenLibrary version too high", (setup(S, -552), r.a[1] = (ULONG)"dos.library",
                                       r.d[0] = 999, call()), 0);
    T("OldOpenLibrary dos", (setup(S, -408), r.a[1] = (ULONG)"dos.library", call()),
      CloseLibrary((struct Library *)r.d0out));
    T("AllocSignal -1", (setup(S, -330), r.d[0] = (ULONG)-1, call()),
      FreeSignal((LONG)(BYTE)r.d0out));
    sig = AllocSignal(-1);
    T("AllocSignal taken", (setup(S, -330), r.d[0] = (ULONG)(LONG)sig, call()), (void)0);
    FreeSignal(sig);
    SetSignal(0, 0xfffff000);
    sig = AllocSignal(-1);
    T("SetSignal one set", (SetSignal(1UL << sig, 1UL << sig), setup(S, -306),
                            r.d[0] = 0, r.d[1] = 0, call()), 0);
    SetSignal(0, 1UL << sig);
    T("SetTaskPri 0", (setup(S, -300), r.a[1] = (ULONG)me, r.d[0] = 0, call()), (void)0);
    T("SetTaskPri -1 back", (setup(S, -300), r.a[1] = (ULONG)me, r.d[0] = (ULONG)-1, call()),
      SetTaskPri(me, 0));
    T("AllocTrap -1", (setup(S, -342), r.d[0] = (ULONG)-1, call()),
      FreeTrap((LONG)(BYTE)r.d0out));

    port.mp_Node.ln_Type = NT_MSGPORT;
    port.mp_Node.ln_Name = NULL;
    port.mp_Flags = PA_SIGNAL;
    port.mp_SigBit = sig;
    port.mp_SigTask = me;
    port.mp_MsgList.lh_Head = (struct Node *)&port.mp_MsgList.lh_Tail;
    port.mp_MsgList.lh_Tail = NULL;
    port.mp_MsgList.lh_TailPred = (struct Node *)&port.mp_MsgList.lh_Head;
    port.mp_MsgList.lh_Type = NT_MESSAGE;


    tr.tr_node.io_Message.mn_ReplyPort = &port;
    tr.tr_node.io_Message.mn_Length = sizeof(tr);
    T("OpenDevice timer", (setup(S, -444), r.a[0] = (ULONG)"timer.device", r.d[0] = UNIT_VBLANK,
                           r.a[1] = (ULONG)&tr, r.d[1] = 0, call()),
      CloseDevice((struct IORequest *)&tr));
    T("OpenDevice missing", (setup(S, -444), r.a[0] = (ULONG)"no.device", r.d[0] = 0,
                             r.a[1] = (ULONG)&tr, r.d[1] = 0, call()), 0);
    OpenDevice((STRPTR)"timer.device", UNIT_VBLANK, (struct IORequest *)&tr, 0);
    T("DoIO addrequest", (tr.tr_node.io_Command = TR_ADDREQUEST, tr.tr_time.tv_secs = 0,
                          tr.tr_time.tv_micro = 1000, setup(S, -456), r.a[1] = (ULONG)&tr, call()), 0);
    T("DoIO bad command", (tr.tr_node.io_Command = 0x7f, setup(S, -456),
                           r.a[1] = (ULONG)&tr, call()), 0);
    T("CheckIO done", (setup(S, -468), r.a[1] = (ULONG)&tr, call()), (void)0);
    T("WaitIO done", (setup(S, -474), r.a[1] = (ULONG)&tr, call()), (void)0);
    CloseDevice((struct IORequest *)&tr);
    FreeSignal(sig);

    P_SECTION("dos");
    T("Open NIL:", (setup(D, -30), r.d[1] = (ULONG)"NIL:", r.d[2] = MODE_OLDFILE, call()),
      Close((BPTR)r.d0out));
    T("Open missing", (setup(D, -30), r.d[1] = (ULONG)"RAM:no/such/file", r.d[2] = MODE_OLDFILE,
                       call()), 0);
    T("IoErr after failure", (setup(D, -132), call()), (void)0);
    fh = Open((STRPTR)tmpname, MODE_NEWFILE);
    T("Write 5", (setup(D, -48), r.d[1] = fh, r.d[2] = (ULONG)"hello", r.d[3] = 5, call()), (void)0);
    T("Write 0", (setup(D, -48), r.d[1] = fh, r.d[2] = (ULONG)"hello", r.d[3] = 0, call()), (void)0);
    T("Seek to start", (setup(D, -66), r.d[1] = fh, r.d[2] = 0, r.d[3] = OFFSET_BEGINNING, call()),
      (void)0);
    T("Seek beyond end", (setup(D, -66), r.d[1] = fh, r.d[2] = 1000, r.d[3] = OFFSET_BEGINNING,
                          call()), Seek(fh, 0, OFFSET_BEGINNING));
    T("Read 3", (setup(D, -42), r.d[1] = fh, r.d[2] = (ULONG)buf, r.d[3] = 3, call()),
      Seek(fh, 0, OFFSET_BEGINNING));
    T("Read at end", (Seek(fh, 0, OFFSET_END), setup(D, -42), r.d[1] = fh, r.d[2] = (ULONG)buf,
                      r.d[3] = 3, call()), 0);
    T("Close", (setup(D, -36), r.d[1] = fh, call()),
      fh = Open((STRPTR)tmpname, MODE_OLDFILE));
    Close(fh);
    T("Input", (setup(D, -54), call()), (void)0);
    T("Output", (setup(D, -60), call()), (void)0);
    T("Lock RAM:", (setup(D, -84), r.d[1] = (ULONG)"RAM:", r.d[2] = ACCESS_READ, call()),
      UnLock((BPTR)r.d0out));
    T("Lock missing", (setup(D, -84), r.d[1] = (ULONG)"RAM:no/such", r.d[2] = ACCESS_READ, call()),
      (void)0);
    lock = Lock((STRPTR)tmpname, ACCESS_READ);
    T("DupLock", (setup(D, -96), r.d[1] = lock, call()), UnLock((BPTR)r.d0out));
    T("ParentDir file", (setup(D, -210), r.d[1] = lock, call()), UnLock((BPTR)r.d0out));
    UnLock(lock);
    lock = Lock((STRPTR)"RAM:", ACCESS_READ);
    T("ParentDir root", (setup(D, -210), r.d[1] = lock, call()), UnLock((BPTR)r.d0out));
    T("CurrentDir", (setup(D, -126), r.d[1] = lock, call()), CurrentDir((BPTR)r.d0out));
    UnLock(lock);
    T("SetProtection", (setup(D, -186), r.d[1] = (ULONG)tmpname, r.d[2] = 0, call()), (void)0);
    T("Rename missing", (setup(D, -78), r.d[1] = (ULONG)"RAM:no/such",
                         r.d[2] = (ULONG)"RAM:other", call()), 0);
    T("CreateDir", (setup(D, -120), r.d[1] = (ULONG)tmpdir, call()),
      (UnLock((BPTR)r.d0out), DeleteFile((STRPTR)tmpdir)));
    T("DeleteFile missing", (setup(D, -72), r.d[1] = (ULONG)"RAM:no/such", call()), (void)0);
    T("DeleteFile", (fh = Open((STRPTR)tmpname, MODE_NEWFILE), Close(fh), setup(D, -72),
                     r.d[1] = (ULONG)tmpname, call()), 0);
    T("LoadSeg missing", (setup(D, -150), r.d[1] = (ULONG)"RAM:no/such", call()), (void)0);
    T("DateStamp", (setup(D, -192), r.d[1] = (ULONG)&fib->fib_Date, call()), (void)0);
    fh = Open((STRPTR)"NIL:", MODE_NEWFILE);
    Close(fh);

    P_SECTION("graphics");
    T("OpenFont missing", (setup(G, -72), r.a[0] = (ULONG)&nota, call()), (void)0);
    T("AllocRaster 32x8", (setup(G, -492), r.d[0] = 32, r.d[1] = 8, call()),
      FreeRaster((PLANEPTR)r.d0out, 32, 8));
    InitBitMap(&bm, 1, 32, 8);
    bm.Planes[0] = AllocRaster(32, 8);
    InitRastPort(&rp);
    rp.BitMap = &bm;
    font = OpenFont(&ta);
    SetFont(&rp, font);
    SetRast(&rp, 0);
    SetAPen(&rp, 1);
    T("TextLength abc", (setup(G, -54), r.a[1] = (ULONG)&rp, r.a[0] = (ULONG)"abc", r.d[0] = 3,
                         call()), 0);
    T("TextLength empty", (setup(G, -54), r.a[1] = (ULONG)&rp, r.a[0] = (ULONG)"abc", r.d[0] = 0,
                           call()), 0);
    T("WritePixel inside", (setup(G, -324), r.a[1] = (ULONG)&rp, r.d[0] = 3, r.d[1] = 3, call()),
      (void)0);
    T("ReadPixel set", (setup(G, -318), r.a[1] = (ULONG)&rp, r.d[0] = 3, r.d[1] = 3, call()), (void)0);
    T("ReadPixel clear", (setup(G, -318), r.a[1] = (ULONG)&rp, r.d[0] = 4, r.d[1] = 3, call()), (void)0);
    CloseFont(font);
    FreeRaster(bm.Planes[0], 32, 8);

    P_SECTION("intuition");
    T("AllocRemember", (setup(I, -396), r.a[0] = (ULONG)&rem, r.d[0] = 32, r.d[1] = MEMF_CLEAR,
                        call()), FreeRemember(&rem, TRUE));
    it.FrontPen = 1; it.BackPen = 0; it.DrawMode = JAM1; it.LeftEdge = 0; it.TopEdge = 0;
    it.ITextFont = &ta; it.IText = (UBYTE *)"abc"; it.NextText = NULL;
    T("IntuiTextLength", (setup(I, -330), r.a[0] = (ULONG)&it, call()), (void)0);
    T("DoubleClick yes", (setup(I, -102), r.d[0] = 10, r.d[1] = 0, r.d[2] = 10, r.d[3] = 100000,
                          call()), 0);
    T("ItemAddress NULL strip", (setup(I, -144), r.a[0] = 0, r.d[0] = 0xffff, call()), (void)0);
    T("ViewAddress", (setup(I, -294), call()), (void)0);

    nw.LeftEdge = 10; nw.TopEdge = 20; nw.Width = 160; nw.Height = 60;
    nw.DetailPen = 0; nw.BlockPen = 1; nw.IDCMPFlags = 0;
    nw.Flags = WINDOWDRAG | WINDOWDEPTH | SMART_REFRESH;
    nw.FirstGadget = NULL; nw.CheckMark = NULL; nw.Title = (UBYTE *)"retflags";
    nw.Screen = NULL; nw.BitMap = NULL;
    nw.MinWidth = nw.MinHeight = nw.MaxWidth = nw.MaxHeight = 0;
    nw.Type = WBENCHSCREEN;
    T("OpenWindow", (setup(I, -204), r.a[0] = (ULONG)&nw, call()),
      CloseWindow((struct Window *)r.d0out));
    win = OpenWindow(&nw);
    if (win) {
        T("ModifyIDCMP", (setup(I, -150), r.a[0] = (ULONG)win, r.d[0] = IDCMP_CLOSEWINDOW, call()),
          0);
        CloseWindow(win);
    }

    CloseLibrary((struct Library *)IntuitionBase);
    CloseLibrary((struct Library *)GfxBase);
    FreeMem(fib, sizeof(*fib));
    return 0;
}
