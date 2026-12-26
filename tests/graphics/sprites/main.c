/*
 * Hardware sprites on the display: simple, overlapping, attached, chained,
 * freed and extended ones, in several screen modes.  The driver
 * (graphics_gtest Sprites*) compares pixels with AmigaOS 3.1's display.
 * Argument: the case.  Prints READY and waits.
 */
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <graphics/gfxbase.h>
#include <graphics/sprite.h>
#include <graphics/view.h>
#include <clib/exec_protos.h>
#include <clib/intuition_protos.h>
#include <clib/graphics_protos.h>
#include <clib/dos_protos.h>
#include <stdio.h>
struct IntuitionBase *IntuitionBase; struct GfxBase *GfxBase;
static UWORD *mk(WORD h, WORD kind)
{
    UWORD *d = AllocMem((h * 2 + 4) * 2, MEMF_CHIP | MEMF_CLEAR); WORD y;
    for (y = 0; y < h; y++) {
        UWORD a = 0xf00f, b = 0xff00 ;           /* 3 0 bits: 3333 2222 0000 1111 */
        if (kind == 1) { a = 0x8001; b = 0x8001; }
        if (kind == 2) { a = 0xffff; b = 0; }
        if (y == 0 || y == h - 1) { a = 0xffff; b = 0xffff; }
        d[2 + y * 2] = a; d[3 + y * 2] = b;
    }
    return d;
}
int main(int argc, char **argv)
{
    static struct NewScreen ns = { 0, 0, 320, 200, 2, 0, 1, 0, CUSTOMSCREEN, NULL, "sprites", NULL, NULL };
    static struct SimpleSprite s[8]; static UWORD pal[4] = { 0x444, 0xfff, 0xf80, 0x08f };
    char m = argc > 1 ? argv[1][0] : 'l'; struct Screen *sc, *s2; struct ViewPort *vp; WORD i, n; UWORD *d[8];
    WORD sx = 1, sy = 1;
    IntuitionBase = (void *)OpenLibrary("intuition.library", 37); GfxBase = (void *)OpenLibrary("graphics.library", 37);
    if (m == 'h' || m == 'i') { ns.Width = 640; ns.ViewModes = HIRES; sx = 2; }
    if (m == 'i') { ns.Height = 400; ns.ViewModes = HIRES | LACE; sy = 2; }
    if (m == 'k') { ns.Height = 400; ns.ViewModes = LACE; }
    if (m == 'd') ns.Depth = 5;
    if (m == 'v') ns.ViewModes = SPRITES;
    if (m == 't') ns.TopEdge = 40;
    if (m == 'w') { sc = LockPubScreen(NULL); sx = 2; } else sc = OpenScreen(&ns);
    if (!sc) return 20;
    vp = &sc->ViewPort;
    if (m != 'w') LoadRGB4(vp, pal, 4);
    if (m == 'd') { for (i = 0; i < 32; i++) { SetAPen(&sc->RastPort, i); RectFill(&sc->RastPort, i * 10, 150, i * 10 + 9, 190); } }
    if (m == 'c') { SetRGB4(vp, 17, 15, 0, 0); SetRGB4(vp, 18, 0, 15, 0); SetRGB4(vp, 19, 0, 0, 15); SetRGB4(vp, 21, 15, 15, 0); SetRGB4(vp, 31, 0, 15, 15); }
    for (i = 1; i < 8; i++) {
        s[i].x = s[i].y = 0; s[i].height = 8 + i; d[i] = mk(s[i].height, i == 4 ? 1 : 0);
        n = GetSprite(&s[i], i);
        if (n != i) printf("GetSprite %d = %d\n", i, n);
    }
    if (m == 'E' || m == 'W') {
        static struct TagItem t[2] = { { SPRITEA_Width, 16 }, { TAG_DONE, 0 } }, g[2] = { { GSTAG_SPRITE_NUM, 2 }, { TAG_DONE, 0 } };
        struct BitMap *bm = AllocBitMap(64, 12, 2, BMF_CLEAR, NULL); struct RastPort rp; struct ExtSprite *e, *e2;
        if (m == 'W') t[0].ti_Data = 32;
        InitRastPort(&rp); rp.BitMap = bm; SetAPen(&rp, 1); RectFill(&rp, 0, 0, 63, 11); SetAPen(&rp, 3); RectFill(&rp, 3, 2, 27, 9); SetAPen(&rp, 2); RectFill(&rp, 6, 4, 11, 7);
        for (i = 1; i < 8; i++) FreeSprite(i);
        e = AllocSpriteDataA(bm, t); e2 = AllocSpriteDataA(bm, t);
        if (!e || !e2) return 21;
        printf("get %ld ww %d fl %04x\n", GetExtSpriteA(e, g), e->es_wordwidth, e->es_flags); fflush(stdout);
        MoveSprite(vp, &e->es_SimpleSprite, 100, 60); printf("chg %ld\n", ChangeExtSpriteA(vp, e, e2, NULL));
        for (i = 0; i < 12; i++) printf("%04x ", e2->es_SimpleSprite.posctldata[i]); printf("\n");
    }
    else if (m == 'M') { for (i = 1; i < 8; i++) MoveSprite(vp, &s[i], i * 30, 40); }     /* no data */
    else if (m == 'e') {
        static WORD xy[8][2] = { {0,0}, {-8,30}, {312,30}, {100,-4}, {140,194}, {180,205}, {0,60}, {304,60} };
        for (i = 1; i < 8; i++) { ChangeSprite(vp, &s[i], d[i]); MoveSprite(vp, &s[i], xy[i][0], xy[i][1]); }
    } else if (m == 'q' || m == 'y' || m == 'z') {      /* above the top edge */
        static WORD yy[8] = { 0, -1, -2, -3, -4, -5, -6, -8 };
        for (i = 1; i < 8; i++) { if (m == 'y' && i != 3) continue; ChangeSprite(vp, &s[i], d[i]); MoveSprite(vp, &s[i], i * 36, m == 'z' ? 8 + yy[i] : yy[i]); }
    } else if (m == 'o') {      /* overlap: priorities */
        for (i = 1; i < 8; i++) { ChangeSprite(vp, &s[i], d[i]); MoveSprite(vp, &s[i], 50 + i * 6, 50 + i * 3); }
    } else if (m == 'a') {      /* attached pair 2/3 */
        for (i = 2; i < 6; i++) { ChangeSprite(vp, &s[i], d[i]); MoveSprite(vp, &s[i], i < 4 ? 50 : 50 + (i - 3) * 20, 50); }
        d[3][1] |= SPRITE_ATTACHED; Delay(10);
        d[5][1] |= SPRITE_ATTACHED; MoveSprite(vp, &s[5], 91, 52);
    } else if (m == 'p') {      /* data poked, chained data, image swapped */
        ChangeSprite(vp, &s[1], d[1]); MoveSprite(vp, &s[1], 20, 40); d[1][6] = 0x5555; d[1][7] = 0;
        MoveSprite(vp, &s[2], 60, 40); ChangeSprite(vp, &s[2], d[2]);
        ChangeSprite(vp, &s[3], d[3]); MoveSprite(vp, &s[3], 100, 40); ChangeSprite(vp, &s[3], d[4]);
        ChangeSprite(NULL, &s[5], d[5]); MoveSprite(NULL, &s[5], 140, 40);
        ChangeSprite(vp, &s[6], d[6]); MoveSprite(vp, &s[6], 180, 40); d[6][0] = (0x2c + 90) << 8 | 0x80; d[6][1] = (0x2c + 100) << 8;
        s[7].height = 4; ChangeSprite(vp, &s[7], d[7]); MoveSprite(vp, &s[7], 220, 40);
        d[7][10] = (0x2c + 60) << 8 | 0x80; d[7][11] = (0x2c + 64) << 8;       /* second image in the chain */
    } else {
        for (i = 1; i < 8; i++) { ChangeSprite(vp, &s[i], d[i]); MoveSprite(vp, &s[i], (i * 36 + (i & 1)) * sx, (40 + i) * sy + (i == 6)); }
    }
    if (m == 'f') { Delay(20); for (i = 1; i < 4; i++) FreeSprite(i); }
    if (m == 'g') { Delay(20); for (i = 1; i < 4; i++) FreeSprite(i); RethinkDisplay(); }
    if (m == 'R') { Delay(20); RethinkDisplay(); }
    if (m == 'r') { Delay(20); RemakeDisplay(); }
    if (m == 'b' || m == 'B') { ns.TopEdge = 0; if (m == 'b') { ns.ViewModes = HIRES; ns.Width = 640; } s2 = OpenScreen(&ns); LoadRGB4(&s2->ViewPort, pal + 1, 3); if (m == 'B') MoveSprite(&s2->ViewPort, &s[3], 5, 150); }
    if (m == 'm') { MoveScreen(sc, 0, 30); }
    for (i = 0; i < 8; i++) if (m == 'l') {
        struct SimpleSprite **q = GfxBase->SimpleSprites;
        printf("%d: num %d data %d x %d y %d h %d ctl %04x %04x slot %s\n", i, s[i].num, s[i].posctldata == d[i], s[i].x, s[i].y, s[i].height,
               i ? d[i][0] : 0, i ? d[i][1] : 0, !q ? "no array" : q[i] == &s[i] ? "sprite" : q[i] ? "other" : "null");
    }
    if (m == 'l') { printf("reserved %02x modes %04x count %d\n", GfxBase->SpriteReserved, vp->Modes, vp->ColorMap->Count);
        for (i = 16; i < 32; i++) printf("%03lx ", GetRGB4(vp->ColorMap, i)); printf("\n"); }
    printf("READY\n");
    fflush(stdout);
    Delay(50 * 60);
    return 0;
}
