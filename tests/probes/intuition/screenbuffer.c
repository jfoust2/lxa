/*
 * Probe: AllocScreenBuffer()/ChangeScreenBuffer()/FreeScreenBuffer() of a
 * plain and a CUSTOMBITMAP screen: which bitmaps come back, whether
 * SB_COPY_BITMAP copies, and which DBufInfo messages arrive.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <intuition/screens.h>
#include <graphics/gfx.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *IntuitionBase;
struct Library *GfxBase;

#define W 320
#define H 200

static struct BitMap cust, mine;

static struct ScreenBuffer *get(struct Screen *s, const char *what, struct BitMap *bm, ULONG flags)
{
    struct ScreenBuffer *sb = AllocScreenBuffer(s, bm, flags);

    probe_s("  "); probe_s(what); probe_s(": ");
    if (!sb) { probe_s("NULL\n"); return NULL; }
    probe_s(!sb->sb_BitMap ? "no bitmap" : sb->sb_BitMap == &s->BitMap ? "embedded" :
            sb->sb_BitMap == s->RastPort.BitMap ? "the rp's" : sb->sb_BitMap == &mine ? "mine" : "a new one");
    probe_s(sb->sb_DBufInfo ? " dbi" : " no dbi");
    if (sb->sb_BitMap) {
        probe_s(" depth "); probe_dec(sb->sb_BitMap->Depth);
        probe_s(" rows "); probe_dec(sb->sb_BitMap->Rows);
        probe_s(" row 100 "); probe_hex(((UWORD *)(sb->sb_BitMap->Planes[0] + 100 * sb->sb_BitMap->BytesPerRow))[0], 4);
    }
    probe_ch('\n');
    return sb;
}

static void run(const char *name, struct BitMap *custom)
{
    struct NewScreen ns = { 0, 0, W, H, 2, 0, 1, 0, CUSTOMSCREEN, NULL, (UBYTE *)"Screen", NULL, NULL };
    struct Screen *s;
    struct ScreenBuffer *a, *b, *c, *d, *x, *y;
    struct MsgPort *safe, *disp;
    struct Window *w;
    int i;

    P_SECTION(name);
    if (custom) { ns.Type |= CUSTOMBITMAP; ns.CustomBitMap = custom; }
    s = OpenScreen(&ns);
    if (!s) { probe_s("  no screen\n"); return; }
    SetAPen(&s->RastPort, 1);
    RectFill(&s->RastPort, 0, 100, 15, 100);
    a = get(s, "SB_SCREEN_BITMAP", NULL, SB_SCREEN_BITMAP);
    b = get(s, "SB_COPY_BITMAP", NULL, SB_COPY_BITMAP);
    c = get(s, "0", NULL, 0);
    d = get(s, "own bitmap", &mine, 0);
    if (d) { FreeScreenBuffer(s, d); }
    d = get(s, "own bitmap, copy", &mine, SB_COPY_BITMAP);
    safe = CreateMsgPort();
    disp = CreateMsgPort();
    x = a ? a : c;
    y = d ? d : b;
    if (x && y && safe && disp) {
        struct ScreenBuffer *l[4] = { y, x, y, x };
        y->sb_DBufInfo->dbi_SafeMessage.mn_ReplyPort = safe;
        y->sb_DBufInfo->dbi_DispMessage.mn_ReplyPort = disp;
        x->sb_DBufInfo->dbi_SafeMessage.mn_ReplyPort = safe;
        x->sb_DBufInfo->dbi_DispMessage.mn_ReplyPort = disp;
        for (i = 0; i < 4; i++) {
            struct Message *m, *n;
            probe_s("  change "); probe_dec(ChangeScreenBuffer(s, l[i]) != 0);
            WaitTOF(); WaitTOF(); WaitTOF();
            m = GetMsg(safe); n = GetMsg(disp);
            probe_s(" safe "); probe_s(!m ? "none" : m == &x->sb_DBufInfo->dbi_SafeMessage ? "first" : m == &y->sb_DBufInfo->dbi_SafeMessage ? "second" : "?");
            probe_s(" disp "); probe_s(!n ? "none" : n == &x->sb_DBufInfo->dbi_DispMessage ? "first" : n == &y->sb_DBufInfo->dbi_DispMessage ? "second" : "?");
            probe_ch('\n');
        }
        w = OpenWindowTags(NULL, WA_CustomScreen, (ULONG)s, WA_Left, 10, WA_Top, 20, WA_Width, 100, WA_Height, 50, TAG_END);
        probe_s("  with a window "); probe_dec(ChangeScreenBuffer(s, y) != 0); probe_ch('\n');
        WaitTOF(); WaitTOF(); WaitTOF();
        ChangeScreenBuffer(s, x);
        WaitTOF(); WaitTOF(); WaitTOF();
        while (GetMsg(safe)) ;
        while (GetMsg(disp)) ;
        if (w) CloseWindow(w);
    }
    FreeScreenBuffer(s, d);
    FreeScreenBuffer(s, c);
    FreeScreenBuffer(s, b);
    FreeScreenBuffer(s, a);
    if (safe) DeleteMsgPort(safe);
    if (disp) DeleteMsgPort(disp);
    CloseScreen(s);
}

int main(void)
{
    int i;

    IntuitionBase = OpenLibrary("intuition.library", 39);
    GfxBase = OpenLibrary("graphics.library", 39);
    if (!IntuitionBase || !GfxBase)
        return 20;
    InitBitMap(&mine, 2, W, H);
    InitBitMap(&cust, 2, W, H);
    for (i = 0; i < 2; i++) {
        mine.Planes[i] = (PLANEPTR)AllocMem(40 * H, MEMF_CHIP | MEMF_CLEAR);
        cust.Planes[i] = (PLANEPTR)AllocMem(40 * H, MEMF_CHIP | MEMF_CLEAR);
        if (!mine.Planes[i] || !cust.Planes[i])
            return 20;
    }
    run("plain screen", NULL);
    ((UWORD *)(mine.Planes[0] + 100 * 40))[0] = 0;
    run("CUSTOMBITMAP", &cust);
    for (i = 0; i < 2; i++) {
        FreeMem(mine.Planes[i], 40 * H);
        FreeMem(cust.Planes[i], 40 * H);
    }
    probe_flush();
    return 0;
}
