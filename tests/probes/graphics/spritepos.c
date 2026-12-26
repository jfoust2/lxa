/*
 * spritepos.c - the control words MoveSprite(), ChangeSprite() and
 * ChangeExtSpriteA() write: old and extended sprites, widths, odd positions,
 * ViewPort modes and offsets.
 */

#include <exec/types.h>
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <graphics/sprite.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/graphics_protos.h>
#include <clib/intuition_protos.h>
#include <stdio.h>
#include "probe.h"

extern struct GfxBase *GfxBase;
extern struct Library *IntuitionBase;

static struct ViewPort *vp, raw;

static void words(const char *what, struct SimpleSprite *s)
{
    printf("  %s: %04x %04x %04x x %d y %d num %d\n", what, s->posctldata[0], s->posctldata[1], s->posctldata[2],
           s->x, s->y, s->num);
}

static void ext(ULONG width, LONG out)
{
    struct TagItem t[] = { { SPRITEA_Width, 16 }, { TAG_IGNORE, 0 }, { TAG_DONE, 0 } };
    static struct TagItem num[] = { { GSTAG_SPRITE_NUM, 3 }, { TAG_DONE, 0 } };
    struct BitMap *bm = AllocBitMap(64, 6, 2, BMF_CLEAR, NULL);
    struct ExtSprite *e, *e2;
    struct RastPort rp;
    UWORD *d;
    WORD x;

    InitRastPort(&rp);
    rp.BitMap = bm;
    SetAPen(&rp, 1);
    RectFill(&rp, 1, 0, 40, 5);
    SetAPen(&rp, 3);
    RectFill(&rp, 12, 1, 19, 4);
    t[0].ti_Data = width;
    if (out)
    {
        t[1].ti_Tag = SPRITEA_OutputHeight;
        t[1].ti_Data = out;
    }
    e = AllocSpriteDataA(bm, t);
    e2 = AllocSpriteDataA(bm, t);
    printf("extended, width %ld, height %ld: %s %s\n", width, out, e ? "ok" : "NULL", e2 ? "ok" : "NULL");
    if (e && e2)
    {
        printf("  wordwidth %d flags %04x height %d\n", e->es_wordwidth, e->es_flags, e->es_SimpleSprite.height);
        d = e->es_SimpleSprite.posctldata;
        printf("  data");
        for (x = 0; x < e->es_wordwidth * 2 * (e->es_SimpleSprite.height + 1); x++)
            printf(" %04x", d[x]);
        printf("\n");
        printf("  GetExtSpriteA %ld\n", GetExtSpriteA(e, num));
        for (x = 100; x < 104; x++)
        {
            MoveSprite(vp, &e->es_SimpleSprite, x, 60);
            words("MoveSprite", &e->es_SimpleSprite);
        }
        ChangeExtSpriteA(vp, e, e2, NULL);
        words("ChangeExtSpriteA", &e2->es_SimpleSprite);
        d = e2->es_SimpleSprite.posctldata;
        printf("  control");
        for (x = 0; x < e->es_wordwidth * 2; x++)
            printf(" %04x", d[x]);
        printf("\n");
        for (x = 40; x < 44; x++)
        {
            MoveSprite(vp, &e2->es_SimpleSprite, x, 20);
            words("MoveSprite new", &e2->es_SimpleSprite);
        }
        FreeSprite(3);
        WaitTOF();
    }
    FreeSpriteData(e);
    FreeSpriteData(e2);
    FreeBitMap(bm);
}

static void simple(UWORD *d)
{
    struct SimpleSprite s = { 0 };
    WORD x;

    s.height = 6;
    s.posctldata = d;
    s.num = 7;
    d[0] = d[1] = 0;
    MoveSprite(vp, &s, 100, 40);
    words("MoveSprite first", &s);
    ChangeSprite(vp, &s, d);
    words("ChangeSprite", &s);
    for (x = 100; x < 105; x++)
    {
        MoveSprite(vp, &s, x, x - 60);
        words("MoveSprite", &s);
    }
    MoveSprite(vp, &s, -9, -3);
    words("MoveSprite", &s);
    MoveSprite(NULL, &s, 100, 60);
    words("no ViewPort", &s);
    /* what the calls keep of the control word: SPRITE_ATTACHED */
    d[1] = 0xffff;
    MoveSprite(vp, &s, 100, 60);
    words("control ffff, MoveSprite", &s);
    d[1] = 0xffff;
    ChangeSprite(vp, &s, d);
    words("control ffff, ChangeSprite", &s);
    d[1] = 0;
    MoveSprite(vp, &s, 100, 60);
    words("control 0, MoveSprite", &s);
    MoveSprite(vp, &s, 100, -50);
    words("above the display", &s);
    MoveSprite(vp, &s, -140, 60);
    words("left of the display", &s);
    MoveSprite(vp, &s, 1000, 600);
    words("far away", &s);
    FreeSprite(7);
    MoveSprite(vp, &s, 30, 60);
    words("freed", &s);
    WaitTOF();
}

int main(void)
{
    static const ULONG modes[] = { LORES_KEY, HIRES_KEY, HIRESLACE_KEY, LORESLACE_KEY, SUPER_KEY };
    UWORD *d = AllocMem(60, MEMF_CHIP | MEMF_CLEAR);
    struct Screen *scr;
    WORD i, c;

    if (!d)
        return 20;
    for (i = 0; i < 5; i++)
    {
        scr = OpenScreenTags(NULL, SA_DisplayID, modes[i], SA_Depth, 2, SA_Top, i == 3 ? 30 : 0, SA_Quiet, TRUE, TAG_DONE);
        printf("mode %05lx: %s\n", modes[i], scr ? "ok" : "no screen");
        if (!scr)
            continue;
        vp = &scr->ViewPort;
        simple(d);
        ext(16, 0);
        ext(32, 0);
        ext(64, 0);
        CloseScreen(scr);
    }
    /* the colours sprites use, on screens of fewer than 32 colours */
    for (i = 1; i < 6; i++)
    {
        scr = OpenScreenTags(NULL, SA_DisplayID, LORES_KEY, SA_Depth, i, SA_Quiet, TRUE, TAG_DONE);
        if (!scr)
            continue;
        printf("depth %d, colours %ld:", i, scr->ViewPort.ColorMap->Count);
        for (c = 16; c < 24; c++)
            printf(" %03lx", GetRGB4(scr->ViewPort.ColorMap, c));
        printf("\n");
        CloseScreen(scr);
    }
    scr = LockPubScreen(NULL);
    vp = &scr->ViewPort;
    printf("Workbench\n");
    ext(16, 4);
    ext(40, 6);
    InitVPort(&raw);
    vp = &raw;
    printf("ViewPort that is not on the display\n");
    simple(d);
    UnlockPubScreen(NULL, scr);
    FreeMem(d, 60);
    return 0;
}
