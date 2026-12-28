/*
 * Probe: Bobs with a DBufPacket (double buffering, Fish 33 dbuf.gels): the
 * background of each of the two bitmaps is saved and restored on its own.
 * Prints what DrawGList() leaves in the Bob, its VSprite and its packet,
 * and what is in both bitmaps.
 */
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/gels.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *GfxBase;

static struct BitMap bm[2];
static struct RastPort rp;
static struct ViewPort vp;
static struct GelsInfo gi;
static struct VSprite head, tail, vs[2];
static struct Bob bob[2];
static struct DBufPacket db[2];
static WORD nextline[8];
static WORD *lastcolor[8];
static struct collTable ct;
static UWORD *mem;              /* chip: images, masks, buffers */

#define SAVE(i) (mem + 64 + (i) * 32)
#define BUFB(i) (mem + 160 + (i) * 32)

static void name(APTR p)
{
    WORD i;
    for (i = 0; i < 2; i++) {
        if (p == (APTR)SAVE(i)) { probe_s("save"); probe_dec(i); return; }
        if (p == (APTR)BUFB(i)) { probe_s("buf"); probe_dec(i); return; }
        if (p == (APTR)&vs[i]) { probe_s("vs"); probe_dec(i); return; }
    }
    probe_s(p == (APTR)&head ? "head" : p == (APTR)&tail ? "tail" : p ? "?" : "0");
}

static LONG count(struct BitMap *b)
{
    LONG x, y, n = 0;
    struct RastPort r;
    InitRastPort(&r);
    r.BitMap = b;
    for (y = 0; y < 60; y++) for (x = 0; x < 128; x++) if (ReadPixel(&r, x, y) == 1) n++;
    return n;
}

static void show(WORD n)
{
    WORD i;
    for (i = 0; i < n; i++) {
        probe_s("  bob"); probe_dec(i);
        probe_s(" old "); probe_dec(vs[i].OldX); probe_ch(','); probe_dec(vs[i].OldY);
        probe_s(" vflags "); probe_hex((UWORD)vs[i].Flags, 4);
        probe_s(" bflags "); probe_hex((UWORD)bob[i].Flags, 4);
        probe_s(" save "); name(bob[i].SaveBuffer);
        if (bob[i].DBuffer) {
            probe_s(" | buf "); probe_dec(db[i].BufX); probe_ch(','); probe_dec(db[i].BufY);
            probe_s(" path "); name(db[i].BufPath);
            probe_s(" buffer "); name(db[i].BufBuffer);
        }
        probe_ch('\n');
    }
    probe_s("  pixels "); probe_dec(count(&bm[0])); probe_ch(' '); probe_dec(count(&bm[1])); probe_ch('\n');
}

static void setup(WORD n, BOOL dbl, WORD flags)
{
    WORD i;
    UBYTE *p;

    SetRast(&rp, 0);
    for (i = 0; i < 2; i++) { rp.BitMap = &bm[i]; SetRast(&rp, 0); }
    rp.BitMap = &bm[0];
    for (p = (UBYTE *)vs, i = 0; i < (WORD)sizeof(vs); i++) p[i] = 0;
    for (p = (UBYTE *)bob, i = 0; i < (WORD)sizeof(bob); i++) p[i] = 0;
    for (p = (UBYTE *)db, i = 0; i < (WORD)sizeof(db); i++) p[i] = 0;
    for (i = 0; i < 96 * 2; i++) mem[64 + i] = 0;
    gi.sprRsrvd = -1;
    InitGels(&head, &tail, &gi);
    gi.nextLine = nextline; gi.lastColor = (WORD **)lastcolor; gi.collHandler = &ct;
    gi.leftmost = 0; gi.rightmost = 127; gi.topmost = 0; gi.bottommost = 59;
    rp.GelsInfo = &gi;
    for (i = 0; i < n; i++) {
        vs[i].Flags = flags; vs[i].X = 10 + i * 8; vs[i].Y = 10 + i * 4;
        vs[i].Height = 8; vs[i].Width = 1; vs[i].Depth = 1;
        vs[i].ImageData = (WORD *)mem; vs[i].BorderLine = (WORD *)(mem + 16); vs[i].CollMask = (WORD *)(mem + 24);
        vs[i].PlanePick = 1; vs[i].VSBob = &bob[i];
        bob[i].BobVSprite = &vs[i]; bob[i].ImageShadow = (WORD *)(mem + 24); bob[i].SaveBuffer = (WORD *)SAVE(i);
        if (dbl) { bob[i].DBuffer = &db[i]; db[i].BufBuffer = (WORD *)BUFB(i); }
        InitMasks(&vs[i]);
        AddBob(&bob[i], &rp);
    }
}

static void frames(WORD n, WORD count)
{
    WORD f, i;
    for (f = 0; f < count; f++) {
        for (i = 0; i < n; i++) { vs[i].X += 3; vs[i].Y += 2; }
        SortGList(&rp);
        DrawGList(&rp, &vp);
        WaitBlit();
        probe_s(" frame "); probe_dec(f); probe_ch('\n');
        show(n);
        rp.BitMap = &bm[(f + 1) & 1];
    }
}

int main(void)
{
    WORD i;

    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    mem = AllocMem(1024, MEMF_CHIP | MEMF_CLEAR);
    for (i = 0; i < 8; i++) mem[i] = 0xffff;
    InitRastPort(&rp);
    InitVPort(&vp);
    for (i = 0; i < 2; i++) { InitBitMap(&bm[i], 1, 128, 60); bm[i].Planes[0] = AllocRaster(128, 60); }
    rp.BitMap = &bm[0];

    P_SECTION("one bob, saveback, packet");
    setup(1, TRUE, SAVEBACK | OVERLAY);
    frames(1, 5);
    P_SECTION("two overlapping bobs, saveback, packet");
    setup(2, TRUE, SAVEBACK | OVERLAY);
    frames(2, 4);
    P_SECTION("RemIBob");
    rp.BitMap = &bm[0];
    RemIBob(&bob[0], &rp, &vp);
    WaitBlit();
    show(2);
    P_SECTION("RemBob, two frames");
    RemBob(&bob[1]);
    show(2);
    frames(2, 3);
    P_SECTION("packet without saveback");
    setup(1, TRUE, OVERLAY);
    frames(1, 3);
    for (i = 0; i < 2; i++) FreeRaster(bm[i].Planes[0], 128, 60);
    FreeMem(mem, 1024);
    CloseLibrary(GfxBase);
    return 0;
}
