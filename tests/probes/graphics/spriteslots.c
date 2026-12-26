/*
 * spriteslots.c - GfxBase->SimpleSprites: which calls enter a sprite in the
 * array of the eight hardware sprites and which take it out.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <graphics/sprite.h>
#include <graphics/view.h>
#include <intuition/screens.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include <stdio.h>
#include "probe.h"

extern struct GfxBase *GfxBase;
extern struct Library *IntuitionBase;

static struct SimpleSprite a, b;
static struct ExtSprite *e, *e2;

static void slots(const char *what)
{
    struct SimpleSprite **s = GfxBase->SimpleSprites;
    WORD i;

    printf("%s: reserved %02x extended %02x slots", what, GfxBase->SpriteReserved, GfxBase->ExtSprites);
    for (i = 1; s && i < 8; i++)
        printf(" %s", !s[i] ? "-" : s[i] == &a ? "a" : s[i] == &b ? "b"
               : s[i] == (struct SimpleSprite *)e ? "e" : s[i] == (struct SimpleSprite *)e2 ? "e2" : "?");
    printf("%s\n", s ? "" : " no array");
}

int main(void)
{
    static struct TagItem num[] = { { GSTAG_SPRITE_NUM, 5 }, { TAG_DONE, 0 } };
    struct Screen *scr = LockPubScreen(NULL);
    struct ViewPort *vp;
    struct BitMap *bm = AllocBitMap(16, 8, 2, BMF_CLEAR, NULL);
    UWORD *d = AllocMem(40, MEMF_CHIP | MEMF_CLEAR), *d2 = AllocMem(40, MEMF_CHIP | MEMF_CLEAR);

    if (!scr || !bm || !d || !d2)
        return 20;
    vp = &scr->ViewPort;
    a.height = b.height = 8;
    slots("start");
    P_LONG("GetSprite 3", GetSprite(&a, 3));
    slots("GetSprite a");
    ChangeSprite(vp, &a, d);
    slots("ChangeSprite a");
    MoveSprite(vp, &a, 0, 300);
    slots("MoveSprite a");
    b.num = 3;
    ChangeSprite(vp, &b, d2);
    slots("ChangeSprite b, same number");
    FreeSprite(3);
    slots("FreeSprite 3");
    b.num = 4;
    ChangeSprite(vp, &b, d2);
    slots("ChangeSprite b, not allocated");
    FreeSprite(4);
    slots("FreeSprite 4");
    e = AllocSpriteDataA(bm, NULL);
    e2 = AllocSpriteDataA(bm, NULL);
    if (e && e2)
    {
        P_LONG("GetExtSpriteA 5", GetExtSpriteA(e, num));
        slots("GetExtSpriteA e");
        MoveSprite(vp, &e->es_SimpleSprite, 0, 300);
        P_LONG("ChangeExtSpriteA", ChangeExtSpriteA(vp, e, e2, NULL));
        slots("ChangeExtSpriteA e, e2");
        FreeSprite(5);
        slots("FreeSprite 5");
        WaitTOF();
        FreeSpriteData(e);
        FreeSpriteData(e2);
    }
    WaitTOF();
    FreeMem(d, 40);
    FreeMem(d2, 40);
    FreeBitMap(bm);
    UnlockPubScreen(NULL, scr);
    return 0;
}
