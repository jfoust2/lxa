/*
 * Probe: DoCollision(): which routine is called for two overlapping
 * VSprites with given MeMask and HitMask bits (bit 0 is the border), with
 * which arguments and how often; and SortGList() with negative places.
 */
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <graphics/gels.h>
#include <graphics/collide.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include "probe.h"

struct Library *GfxBase;
static struct RastPort rp;
static struct BitMap bm;
static struct GelsInfo gi;
static struct VSprite head, tail, vs[4];
static WORD nextline[8], *lastcolor[8];
static struct collTable ct;
static UWORD *mem;

static void vsname(LONG p)
{
    WORD i;
    for (i = 0; i < 4; i++) if (p == (LONG)&vs[i]) { probe_s("vs"); probe_dec(i); return; }
    probe_dec((WORD)p);
}
static void hit(WORD n, LONG a, LONG b)
{
    probe_s(" ["); probe_dec(n); probe_s(": "); vsname(a); probe_ch(' '); vsname(b); probe_ch(']');
}
static void r0(LONG a, LONG b) { hit(0, a, b); }
static void r1(LONG a, LONG b) { hit(1, a, b); }
static void r2(LONG a, LONG b) { hit(2, a, b); }
static void r3(LONG a, LONG b) { hit(3, a, b); }
static void r15(LONG a, LONG b) { hit(15, a, b); }

static void make(WORD i, WORD x, WORD y, UWORD me, UWORD hitm)
{
    vs[i].Flags = VSPRITE; vs[i].X = x; vs[i].Y = y; vs[i].Height = 4; vs[i].Width = 1; vs[i].Depth = 2;
    vs[i].MeMask = me; vs[i].HitMask = hitm;
    vs[i].ImageData = (WORD *)mem; vs[i].BorderLine = (WORD *)(mem + 16); vs[i].CollMask = (WORD *)(mem + 24);
    InitMasks(&vs[i]);
    AddVSprite(&vs[i], &rp);
}

static void pair(UWORD me0, UWORD hit0, UWORD me1, UWORD hit1, WORD x)
{
    InitGels(&head, &tail, &gi);
    SetCollision(0, (void *)r0, &gi);       /* InitGels() clears it */
    make(0, x, 20, me0, hit0);
    make(1, x + 4, 21, me1, hit1);
    probe_s("  "); probe_hex(me0, 4); probe_ch('/'); probe_hex(hit0, 4); probe_ch(' ');
    probe_hex(me1, 4); probe_ch('/'); probe_hex(hit1, 4); probe_s(" x "); probe_dec(x); probe_ch(':');
    SortGList(&rp);
    DoCollision(&rp);
    probe_ch('\n');
}

int main(void)
{
    WORD i;
    struct VSprite *v;

    GfxBase = OpenLibrary((STRPTR)"graphics.library", 37);
    mem = AllocMem(256, MEMF_CHIP | MEMF_CLEAR);
    for (i = 0; i < 8; i++) mem[i] = 0xffff;
    InitRastPort(&rp);
    InitBitMap(&bm, 1, 128, 64);
    bm.Planes[0] = AllocRaster(128, 64);
    rp.BitMap = &bm;
    rp.GelsInfo = &gi;
    gi.sprRsrvd = -4; gi.nextLine = nextline; gi.lastColor = lastcolor; gi.collHandler = &ct;
    gi.leftmost = 0; gi.rightmost = 99; gi.topmost = 0; gi.bottommost = 99;
    SetCollision(0, (void *)r0, &gi); SetCollision(1, (void *)r1, &gi); SetCollision(2, (void *)r2, &gi);
    SetCollision(3, (void *)r3, &gi); SetCollision(15, (void *)r15, &gi);

    P_SECTION("the border routine after InitGels()");
    probe_dec((LONG)ct.collPtrs[0] == (LONG)r0);
    InitGels(&head, &tail, &gi);
    probe_ch(' '); probe_dec(ct.collPtrs[0] != NULL); probe_ch(' '); probe_dec((LONG)ct.collPtrs[1] == (LONG)r1); probe_ch('\n');
    P_SECTION("me/hit of two overlapping VSprites");
    pair(1, 1, 1, 1, 20);
    pair(1, 1, 1, 1, -3);
    pair(2, 2, 2, 2, 20);
    pair(3, 3, 3, 3, 20);
    pair(2, 0, 0, 2, 20);
    pair(0, 2, 2, 0, 20);
    pair(6, 0, 0, 6, 20);
    pair(6, 6, 6, 6, 20);
    pair(2, 4, 4, 2, 20);
    pair(0x8002, 0, 0, 0x8000, 20);
    pair(12, 4, 4, 8, 20);
    pair(1, 2, 2, 1, 20);
    pair(0, 1, 0, 1, 95);
    pair(0, 2, 0, 2, 95);
    P_SECTION("borders 10,10 - 89,89");
    gi.leftmost = 10; gi.rightmost = 89; gi.topmost = 10; gi.bottommost = 89;
    pair(1, 1, 1, 1, 5);
    pair(1, 1, 1, 1, 10);
    pair(1, 1, 1, 1, 9);
    pair(1, 1, 1, 1, 80);
    pair(1, 1, 1, 1, 74);
    pair(0, 2, 0, 0, 5);
    pair(2, 2, 2, 2, 5);
    pair(1, 1, 1, 1, -30);
    pair(1, 1, 1, 1, 200);

    P_SECTION("sorting");
    InitGels(&head, &tail, &gi);
    make(0, 20, 30, 0, 0); make(1, 5, -5, 0, 0); make(2, -7, 30, 0, 0); make(3, 5, 200, 0, 0);
    probe_s(" added:");
    for (v = head.NextVSprite; v != &tail; v = v->NextVSprite) { probe_ch(' '); vsname((LONG)v); }
    vs[3].Y = -9; vs[1].X = 300; vs[1].Y = 30;
    SortGList(&rp);
    probe_s("\n sorted:");
    for (v = head.NextVSprite; v != &tail; v = v->NextVSprite) { probe_ch(' '); vsname((LONG)v); }
    probe_ch('\n');
    FreeRaster(bm.Planes[0], 128, 64);
    FreeMem(mem, 256);
    CloseLibrary(GfxBase);
    return 0;
}
