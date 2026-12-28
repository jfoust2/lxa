/*
 * lxa_gfxhost.c - the pixel loops of graphics.library's Text(),
 * BltTemplate() and Draw(), done by the host.
 *
 * The emulated CPU counts several cycles for an instruction that takes one
 * on the 68040 of the reference machine, so these loops cost ten times and
 * more what they cost there (every ROM cycle is emulated time).  The ROM
 * does the layout and the clipping and passes what is left; the time they
 * take on AmigaOS 3.1 is charged, as for BltBitMap().
 *
 * The argument blocks are arrays of LONGs, see lxa_graphics.c.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include "m68k.h"
#include "lxa_vclock.h"
#include "lxa_gfxhost.h"

#define ARG(n)   m68k_read_memory_32(args + 4 * (n))
#define SARG(n)  ((int32_t)ARG(n))

/* what the ROM's own part of the calls takes (microseconds measured with
 * a loop of calls), taken off the time to charge */
#define FILL_ROM_NS     45000u
#define PIXEL_NS        1000u
#define PIXEL_LAYER_NS  12000u
/* AreaEnd(): a call, a dot of the edges, a step of a quarter ellipse */
#define AREA_NS         100000u
#define AREA_DOT_NS     2000u
#define AREA_STEP_NS    75000u
/* Flood(), a pixel */
#define FLOOD_NS        18000u
#define FLOOD_LAYER_NS  30000u
#define FLOOD_PLANE_NS  8000u

static void charge_ns(uint64_t ns)
{
    vclock_consume((uint32_t)(ns * vclock_cpu_hz() / 1000000000ull));
}

static int word_at(uint32_t addr)
{
    return (int16_t)m68k_read_memory_16(addr);
}

/* the glyphs of a string ORed into a one-bit template, unclipped fonts of
 * any width: 0 TextFont, 1 string, 2 count, 3 rows, 4 bytes per row, 5
 * width of the template, 6 its left edge relative to the pen position,
 * 7 TxSpacing, 8 italic */
void gfxhost_glyphs(uint32_t args)
{
    uint32_t font = ARG(0), string = ARG(1), count = ARG(2), rows = ARG(3), bpr = ARG(4);
    int tw = SARG(5), ox = SARG(6), spacing = SARG(7), italic = SARG(8), x = 0;
    int ysize = m68k_read_memory_16(font + 20), flags = m68k_read_memory_8(font + 23);
    int xsize = m68k_read_memory_16(font + 24), baseline = m68k_read_memory_16(font + 26);
    int lo = m68k_read_memory_8(font + 32), hi = m68k_read_memory_8(font + 33);
    uint32_t data = m68k_read_memory_32(font + 34), modulo = m68k_read_memory_16(font + 38);
    uint32_t loc = m68k_read_memory_32(font + 40), space = m68k_read_memory_32(font + 44);
    uint32_t kern = m68k_read_memory_32(font + 48);
    int prop = (flags & 0x20) || kern || space;

    if (!data || !loc)
        return;
    for (uint32_t i = 0; i < count; i++) {
        int c = m68k_read_memory_8(string + i), idx = c < lo || c > hi ? hi - lo + 1 : c - lo;
        uint32_t cl = m68k_read_memory_32(loc + 4 * idx), gpos = cl >> 16;
        int gw = (int16_t)cl, gx = x;

        if (prop) {
            if (kern)
                gx += word_at(kern + 2 * idx);
            x = gx + (space ? word_at(space + 2 * idx) : xsize);
        } else
            x += xsize;
        x += spacing;
        for (int r = 0; r < ysize; r++) {
            int px = gx - ox, cached = -1;
            uint8_t byte = 0;

            if (italic) {
                int d = baseline - r;
                px += d >= 0 ? d / 2 : -((1 - d) / 2);
            }
            for (int col = 0; col < gw; col++, px++) {
                int b = (int)(gpos + col);

                if ((b >> 3) != cached) {
                    cached = b >> 3;
                    byte = m68k_read_memory_8(data + r * modulo + cached);
                }
                if ((byte & (0x80 >> (b & 7))) && px >= 0 && px < tw) {
                    uint32_t a = rows + r * bpr + (px >> 3);
                    m68k_write_memory_8(a, m68k_read_memory_8(a) | (0x80 >> (px & 7)));
                }
            }
        }
    }
    charge_ns((uint64_t)count * (3000u + 250u * (unsigned)ysize));
}

/* a one-bit template drawn without clipping: 0 BitMap, 1 source, 2 its first
 * bit, 3 bytes per source row, 4 x, 5 y, 6 width, 7 height, 8 FgPen, 9 BgPen,
 * 10 Mask, 11 flags */
void gfxhost_template(uint32_t args)
{
    uint32_t bm = ARG(0), src = ARG(1), mod = ARG(3), fg = ARG(8), bg = ARG(9), mask = ARG(10), flags = ARG(11);
    int srcbit = SARG(2), x0 = SARG(4), y0 = SARG(5), w = SARG(6), h = SARG(7), planes = 0;
    uint32_t bpr = m68k_read_memory_16(bm);
    int depth = m68k_read_memory_8(bm + 5), bx0 = x0 >> 3, bx1 = (x0 + w - 1) >> 3;

    for (int p = 0; p < depth && p < 8; p++) {
        uint32_t plane = m68k_read_memory_32(bm + 8 + 4 * p);
        int f = (fg >> p) & 1, b = (bg >> p) & 1;

        if (!(mask & (1u << p)) || !plane || plane == 0xffffffffu || ((flags & GFXHOST_COMPLEMENT) && !f))
            continue;
        planes++;
        for (int r = 0; r < h; r++) {
            uint32_t s = src + (uint32_t)(r * (int32_t)mod), d = plane + (uint32_t)(y0 + r) * bpr;

            for (int bx = bx0; bx <= bx1; bx++) {
                int sb = srcbit + bx * 8 - x0;      /* the source bit of the byte's first pixel */
                uint8_t edge = 0xff, v, old;

                if (sb >= 0)
                    v = (uint8_t)(((m68k_read_memory_8(s + (sb >> 3)) << 8 |
                                    ((sb & 7) ? m68k_read_memory_8(s + (sb >> 3) + 1) : 0)) >> (8 - (sb & 7))));
                else
                    v = (uint8_t)(m68k_read_memory_8(s) >> -sb);
                if (bx == bx0)
                    edge &= 0xff >> (x0 & 7);
                if (bx == bx1)
                    edge &= (uint8_t)(0xff << (7 - ((x0 + w - 1) & 7)));
                if (flags & GFXHOST_INVERS)
                    v = ~v;
                v &= edge;
                old = m68k_read_memory_8(d + bx);
                if (flags & GFXHOST_COMPLEMENT)
                    old ^= v;
                else if (flags & GFXHOST_JAM2)
                    old = (old & ~edge) | (f ? v : 0) | (b ? edge & ~v : 0);
                else if (f)
                    old |= v;
                else
                    old &= ~v;
                m68k_write_memory_8(d + bx, old);
            }
        }
    }
    charge_ns(20000u + (uint64_t)planes * h * (((x0 + w - 1) >> 4) - (x0 >> 4) + 1) * 300u);
}

/* a solid line drawn without clipping: 0 BitMap, 1 x0, 2 y0, 3 x1, 4 y1,
 * 5 pen, 6 Mask, 7 flags */
void gfxhost_line(uint32_t args)
{
    uint32_t bm = ARG(0), pen = ARG(5), mask = ARG(6), flags = ARG(7);
    int x0 = SARG(1), y0 = SARG(2), x1 = SARG(3), y1 = SARG(4), planes = 0;
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0;
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, len = dx > -dy ? dx : -dy;
    uint32_t bpr = m68k_read_memory_16(bm);
    int depth = m68k_read_memory_8(bm + 5);

    for (int p = 0; p < depth && p < 8; p++) {
        uint32_t plane = m68k_read_memory_32(bm + 8 + 4 * p);
        int set = (pen >> p) & 1, x = x0, y = y0, err = dx + dy;

        if (!(mask & (1u << p)) || !plane || plane == 0xffffffffu || ((flags & GFXHOST_COMPLEMENT) && !set))
            continue;
        planes++;
        for (int i = 0; i <= len; i++) {
            uint32_t a = plane + (uint32_t)y * bpr + (x >> 3);
            uint8_t bit = 0x80 >> (x & 7), v = m68k_read_memory_8(a);
            int e2 = 2 * err;

            m68k_write_memory_8(a, (flags & GFXHOST_COMPLEMENT) ? v ^ bit : set ? v | bit : v & ~bit);
            if (e2 >= dy) {
                err += dy;
                x += sx;
            }
            if (e2 <= dx) {
                err += dx;
                y += sy;
            }
        }
    }
    charge_ns((uint64_t)planes * (len + 1) * 1050u);
}

/* ------------------------------------------------------------------------
 * RastPort drawing through the layer: fills and single pixels
 * ------------------------------------------------------------------------ */

/* struct RastPort, struct Layer and struct ClipRect */
#define RP_LAYER     0
#define RP_BITMAP    4
#define RP_AREAPTRN  8
#define RP_MASK      24
#define RP_FGPEN     25
#define RP_BGPEN     26
#define RP_DRAWMODE  28
#define RP_AREAPTSZ  29
#define RP_MINTERMS  40
#define L_CLIPRECT   8
#define L_MINX       16
#define L_MINY       18
#define L_FLAGS      30
#define L_SCROLLX    44
#define L_SCROLLY    46
#define L_SUPER      4      /* LAYERSUPER */
#define CR_OBSCURED  8
#define CR_BITMAP    12
#define CR_BOUNDS    16

#define DM_JAM2       1
#define DM_COMPLEMENT 2
#define DM_INVERSVID  4

struct hostbm
{
    uint32_t bpr, planes[8];
    int      width, rows, depth;
};

/* FALSE: an RTG bitmap (see lxa_rtg.h), which the ROM hands to lxa_rtg.c */
static int read_bitmap(uint32_t bm, struct hostbm *b)
{
    int pad = m68k_read_memory_16(bm + 6);

    if ((pad & 0xfff0) == 0xf8c0)
        return 0;
    b->bpr = m68k_read_memory_16(bm);
    b->rows = m68k_read_memory_16(bm + 2);
    b->depth = m68k_read_memory_8(bm + 5);
    /* an interleaved bitmap: BytesPerRow covers the rows of all planes */
    b->width = (int)(pad == 0x805c && b->depth > 1 ? b->bpr / b->depth : b->bpr) * 8;
    if (b->depth > 8)
        b->depth = 8;
    for (int p = 0; p < b->depth; p++) {
        b->planes[p] = m68k_read_memory_32(bm + 8 + 4 * p);
        if (b->planes[p] == 0xffffffffu)
            b->planes[p] = 0;
    }
    return 1;
}

struct fill
{
    int      pen, bgpen, dm, planemask, pattern;
    uint32_t pat;
    int      patrows, multi;
    uint32_t mask;              /* one-bit mask or 0 ... */
    int      maskbpr, maskx, masky; /* ... and the position of its bit 0 */
};

/* the box of a bitmap; ox/oy: from bitmap to RastPort coordinates */
static void fill_box(const struct hostbm *b, int x0, int y0, int x1, int y1, int ox, int oy,
                     const struct fill *f, uint64_t *ns, uint64_t *last)
{
    int bx0, bx1;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= b->width) x1 = b->width - 1;
    if (y1 >= b->rows) y1 = b->rows - 1;
    if (x0 > x1 || y0 > y1)
        return;
    bx0 = x0 >> 3;
    bx1 = x1 >> 3;
    for (int p = 0; p < b->depth; p++) {
        int fg = (f->pen >> p) & 1, bg = (f->bgpen >> p) & 1;

        if (!b->planes[p] || !(f->planemask & (1 << p)))
            continue;
        *ns += *last;
        *last = 6300u + (uint64_t)((x1 >> 4) - (x0 >> 4) + 1) * (y1 - y0 + 1) * 930u;
        if (!f->pattern && (f->dm & DM_COMPLEMENT) && !fg)
            continue;
        for (int y = y0; y <= y1; y++) {
            uint32_t d = b->planes[p] + (uint32_t)y * b->bpr, w = 0xffffffffu;

            if (f->pattern) {
                int row = (y + oy) & (f->patrows - 1);

                w = m68k_read_memory_16(f->pat + 2 * ((f->multi ? p * f->patrows : 0) + row));
                if (f->dm & DM_INVERSVID)
                    w ^= 0xffff;
                w |= w << 16;
            }
            for (int bx = bx0; bx <= bx1; bx++) {
                uint8_t sel = 0xff, v = (uint8_t)(w >> (24 - ((bx * 8 + ox) & 15))), old, new;

                if (bx == bx0)
                    sel &= 0xff >> (x0 & 7);
                if (bx == bx1)
                    sel &= (uint8_t)(0xff << (7 - (x1 & 7)));
                if (f->mask) {
                    uint32_t m = f->mask + (uint32_t)((y + oy - f->masky) * f->maskbpr);
                    int mb = bx * 8 + ox - f->maskx, lastbit = x1 + ox - f->maskx;

                    if (mb < 0)
                        sel &= m68k_read_memory_8(m) >> -mb;
                    else {
                        unsigned two = m68k_read_memory_8(m + (mb >> 3)) << 8;

                        if ((mb & 7) && (mb >> 3) < (lastbit >> 3))
                            two |= m68k_read_memory_8(m + (mb >> 3) + 1);
                        sel &= (uint8_t)(two >> (8 - (mb & 7)));
                    }
                }
                if (!sel)
                    continue;
                old = m68k_read_memory_8(d + bx);
                if (f->dm & DM_COMPLEMENT)
                    new = old ^ (v & sel);
                else {
                    new = fg ? old | (v & sel) : old & ~(v & sel);
                    if (f->pattern && (f->dm & DM_JAM2))
                        new = bg ? new | (~v & sel) : new & ~(~v & sel);
                }
                if (new != old)
                    m68k_write_memory_8(d + bx, new);
            }
        }
    }
}

/*
 * A rectangle, or the pixels of it that a one-bit mask selects, filled with
 * a pen or the area pattern: 0 RastPort, 1-4 xMin yMin xMax yMax, 5 pen,
 * 6 draw mode, 7 use the pattern, 8 mask or 0, 9 its bytes per row, 10 the x
 * of its bit 0 (row 0 is yMin).  Obscured parts of a SMART_REFRESH layer go
 * to their backing store.  Returns 0, with nothing drawn, for RTG bitmaps.
 *
 * Time on 3.1 (Copperline A4000, plane blits run while the CPU prepares the
 * next): 6.3 us + 0.93 us a word for each plane, a call at least 45 us, 58
 * with a layer, 65-95 and 27 a plane with a pattern.
 */
uint32_t gfxhost_fill(uint32_t args)
{
    uint32_t rp = ARG(0), layer = m68k_read_memory_32(rp + RP_LAYER);
    int x0 = (int16_t)ARG(1), y0 = (int16_t)ARG(2), x1 = (int16_t)ARG(3), y1 = (int16_t)ARG(4);
    struct hostbm b;
    struct fill f;
    uint64_t ns = 0, last = 0, base;

    if (!read_bitmap(m68k_read_memory_32(rp + RP_BITMAP), &b))
        return 0;
    f.pen = ARG(5) & 0xff;
    f.dm = ARG(6) & 0xff;
    f.pattern = ARG(7) != 0;
    f.bgpen = m68k_read_memory_8(rp + RP_BGPEN);
    f.planemask = m68k_read_memory_8(rp + RP_MASK);
    f.pat = m68k_read_memory_32(rp + RP_AREAPTRN);
    f.mask = ARG(8);
    f.maskbpr = SARG(9);
    f.maskx = SARG(10);
    f.masky = y0;
    f.multi = 0;
    f.patrows = 1;
    if (f.pattern) {
        int sz = (int8_t)m68k_read_memory_8(rp + RP_AREAPTSZ);

        if (!f.pat)
            return 1;
        f.pen = m68k_read_memory_8(rp + RP_FGPEN);
        f.multi = sz < 0;
        if (sz < 0)
            sz = -sz;
        f.patrows = sz < 15 ? 1 << sz : 1;
    }
    /* JAM2|COMPLEMENT inverts all of it, whatever the pattern (3.1, probe
     * graphics/fillmix) */
    if (f.pattern && (f.dm & (DM_JAM2 | DM_COMPLEMENT)) == (DM_JAM2 | DM_COMPLEMENT)) {
        f.pattern = 0;
        f.pen = 0xff;
    }
    if (x0 > x1 || y0 > y1)
        return 1;

    if (layer) {
        int super = m68k_read_memory_16(layer + L_FLAGS) & L_SUPER;
        int ox = word_at(layer + L_MINX) - (super ? 0 : word_at(layer + L_SCROLLX));
        int oy = word_at(layer + L_MINY) - (super ? 0 : word_at(layer + L_SCROLLY));

        for (uint32_t cr = m68k_read_memory_32(layer + L_CLIPRECT); cr; cr = m68k_read_memory_32(cr)) {
            uint32_t store = m68k_read_memory_32(cr + CR_BITMAP);
            int obscured = m68k_read_memory_32(cr + CR_OBSCURED) != 0;
            int cx0 = word_at(cr + CR_BOUNDS), cy0 = word_at(cr + CR_BOUNDS + 2);
            int cx1 = word_at(cr + CR_BOUNDS + 4), cy1 = word_at(cr + CR_BOUNDS + 6);
            int ax0 = x0 + ox > cx0 ? x0 + ox : cx0, ay0 = y0 + oy > cy0 ? y0 + oy : cy0;
            int ax1 = x1 + ox < cx1 ? x1 + ox : cx1, ay1 = y1 + oy < cy1 ? y1 + oy : cy1;

            if (ax0 > ax1 || ay0 > ay1 || (obscured && !store))
                continue;
            if (obscured) {
                struct hostbm sb;

                if (read_bitmap(store, &sb))
                    fill_box(&sb, ax0 - cx0, ay0 - cy0, ax1 - cx0, ay1 - cy0, cx0 - ox, cy0 - oy, &f,
                             &ns, &last);
            } else
                fill_box(&b, ax0, ay0, ax1, ay1, -ox, -oy, &f, &ns, &last);
        }
    } else
        fill_box(&b, x0, y0, x1, y1, 0, 0, &f, &ns, &last);

    base = layer ? 58000 : 45000;
    if (f.pattern) {
        base += 20000 + (layer ? 15000 : 0) + 27000u * (unsigned)b.depth;
        last += last ? 35000 : 0;
    } else if (f.mask && layer)
        base += 27000;
    if (last < base)
        last = base;
    ns += last;
    if (ns > FILL_ROM_NS)
        charge_ns(ns - FILL_ROM_NS);
    return 1;
}

/* did the program write the minterms itself?  gfx_custom_minterms() */
static int custom_minterms(uint32_t rp, int depth)
{
    int fam = 0x1f, any = 0;

    for (int i = 0; i < depth; i++) {
        int m = m68k_read_memory_8(rp + RP_MINTERMS + i);

        any |= m;
        switch (m) {
            case 0x0a: case 0x3a: case 0xca: case 0xfa: fam &= 0x01; break;
            case 0x2a: case 0xea:                       fam &= 0x02; break;
            case 0x8a: case 0xba:                       fam &= 0x04; break;
            case 0x6a:                                  fam &= 0x08; break;
            case 0x9a:                                  fam &= 0x10; break;
            default:                                    fam = 0;     break;
        }
    }
    return !fam && any;
}

/* one pixel read or written through the layer; -1 outside, -2 not done */
static uint32_t pixel_rw(uint32_t rp, int x, int y, uint32_t rd)
{
    uint32_t layer = m68k_read_memory_32(rp + RP_LAYER), a, color = 0;
    struct hostbm b;
    int bit, pen = 0, dm = 0, planemask = 0;

    if (!read_bitmap(m68k_read_memory_32(rp + RP_BITMAP), &b) || (!rd && custom_minterms(rp, b.depth)))
        return (uint32_t)-2;
    if (!rd) {
        dm = m68k_read_memory_8(rp + RP_DRAWMODE);
        planemask = m68k_read_memory_8(rp + RP_MASK);
        /* JAM1|INVERSVID and COMPLEMENT|INVERSVID draw nothing */
        if ((dm & DM_INVERSVID) && ((dm & DM_COMPLEMENT) || !(dm & DM_JAM2)))
            return 0;
        pen = m68k_read_memory_8(rp + ((dm & DM_INVERSVID) ? RP_BGPEN : RP_FGPEN));
    }
    if (layer) {
        int super = m68k_read_memory_16(layer + L_FLAGS) & L_SUPER;
        uint32_t cr;

        x = (int16_t)(x + word_at(layer + L_MINX) - (super ? 0 : word_at(layer + L_SCROLLX)));
        y = (int16_t)(y + word_at(layer + L_MINY) - (super ? 0 : word_at(layer + L_SCROLLY)));
        if (!rd && (x < 0 || y < 0 || x >= b.width || y >= b.rows))
            return (uint32_t)-1;
        for (cr = m68k_read_memory_32(layer + L_CLIPRECT); cr; cr = m68k_read_memory_32(cr)) {
            int cx0 = word_at(cr + CR_BOUNDS), cy0 = word_at(cr + CR_BOUNDS + 2);
            uint32_t store;

            if (x < cx0 || y < cy0 || x > word_at(cr + CR_BOUNDS + 4) || y > word_at(cr + CR_BOUNDS + 6))
                continue;
            if (!m68k_read_memory_32(cr + CR_OBSCURED))
                break;
            store = m68k_read_memory_32(cr + CR_BITMAP);
            if (!store)
                return (uint32_t)-1;
            if (!read_bitmap(store, &b))
                return (uint32_t)-2;
            x -= cx0;
            y -= cy0;
            break;
        }
        if (!cr)
            return (uint32_t)-1;
    }
    if (x < 0 || y < 0 || x >= b.width || y >= b.rows)
        return (uint32_t)-1;

    a = (uint32_t)y * b.bpr + (x >> 3);
    bit = 0x80 >> (x & 7);
    for (int p = 0; p < b.depth; p++) {
        int v;

        if (!b.planes[p] || (!rd && !(planemask & (1 << p))))
            continue;
        v = m68k_read_memory_8(b.planes[p] + a);
        if (rd)
            color |= (v & bit) ? 1u << p : 0;
        else
            m68k_write_memory_8(b.planes[p] + a, (dm & DM_COMPLEMENT) ? v ^ bit : ((pen >> p) & 1) ? v | bit : v & ~bit);
    }
    return color;
}

/* the time of a pixel or n of them: a layer costs more, and each plane */
static uint64_t per_plane(uint32_t rp, unsigned call, unsigned layer, unsigned plane)
{
    return call + (m68k_read_memory_32(rp + RP_LAYER) ? layer : 0) +
           (uint64_t)plane * m68k_read_memory_8(m68k_read_memory_32(rp + RP_BITMAP) + 5);
}

uint32_t gfxhost_pixel(uint32_t rp, int x, int y, uint32_t rd)
{
    uint32_t res = pixel_rw(rp, x, y, rd);

    if (res < 0xfffffffeu)
        charge_ns(per_plane(rp, PIXEL_NS, PIXEL_LAYER_NS, rd ? 1000 : 1700));
    return res;
}

/* RastPort.minterms as SetAPen(), SetBPen() and SetDrMd() leave them */
void gfxhost_minterms(uint32_t rp)
{
    /* by (FgPen bit, BgPen bit) = index f * 2 + b, per mode */
    static const uint8_t t[4][4] = {
        { 0x2a, 0x2a, 0xea, 0xea },     /* JAM1 */
        { 0x0a, 0x3a, 0xca, 0xfa },     /* JAM2 */
        { 0x8a, 0x8a, 0xba, 0xba },     /* JAM1|INVERSVID */
        { 0x0a, 0xca, 0x3a, 0xfa },     /* JAM2|INVERSVID */
    };
    int dm = m68k_read_memory_8(rp + RP_DRAWMODE);
    int fg = m68k_read_memory_8(rp + RP_FGPEN), bg = m68k_read_memory_8(rp + RP_BGPEN);

    for (int i = 0; i < 8; i++, fg >>= 1, bg >>= 1)
        m68k_write_memory_8(rp + RP_MINTERMS + i,
                            (dm & DM_COMPLEMENT) ? ((dm & DM_INVERSVID) ? 0x9a : 0x6a)
                                : t[(dm & DM_JAM2) | ((dm & DM_INVERSVID) ? 2 : 0)][((fg & 1) << 1) | (bg & 1)]);
}

/* ------------------------------------------------------------------------
 * the mask of AreaEnd()
 * ------------------------------------------------------------------------ */

struct areamask
{
    uint32_t buf;
    int      minx, miny, maxx, maxy, wx0, bpr;
};

enum { AM_SET, AM_CLEAR, AM_TOGGLE };

static void am_dot(const struct areamask *m, int x, int y, int op)
{
    uint32_t a;
    int bit = 0x80 >> (x & 7), v;

    if (x < m->minx || x > m->maxx || y < m->miny || y > m->maxy)
        return;
    a = m->buf + (uint32_t)((y - m->miny) * m->bpr + (((x >> 4) - m->wx0) << 1) + ((x & 15) >> 3));
    v = m68k_read_memory_8(a);
    m68k_write_memory_8(a, op == AM_SET ? v | bit : op == AM_CLEAR ? v & ~bit : v ^ bit);
}

/* the pixels of a line in Draw() order.  dots: toggle the one
 * pixel of each row, without the lower end row, of the same pixels: the first
 * one of a row on the way down, the last one on the way up (AmigaOS 3.1, probe
 * graphics/fillmix); otherwise op on all.  Returns its length */
static int am_line(const struct areamask *m, int x0, int y0, int x1, int y1, int dots, int op)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0;
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
    int down = y0 < y1, low = down ? y1 : y0, newrow = 1;

    if (dots && y0 == y1)
        return 0;
    for (;;) {
        int e2 = 2 * err, x = x0, y = y0, end = x0 == x1 && y0 == y1;

        if (!end && e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (!end && e2 <= dx) {
            err += dx;
            y0 += sy;
        }
        if (!dots)
            am_dot(m, x, y, op);
        else if (y != low && (down ? newrow : end || y0 != y))
            am_dot(m, x, y, AM_TOGGLE);
        if (end)
            break;
        newrow = y0 != y;
    }
    return (dx > -dy ? dx : -dy) + 1;
}

/* a point of the ellipse; dots: the outermost pixel on both sides of every
 * row toggles one dot (the first point of a quadrant step that reaches a new
 * row is the outermost one) */
static void am_ellipse_point(const struct areamask *m, int cx, int cy, int x, int y, int dots, int op, int *lasty)
{
    if (!dots) {
        am_dot(m, cx + x, cy + y, op);
        am_dot(m, cx - x, cy + y, op);
        am_dot(m, cx + x, cy - y, op);
        am_dot(m, cx - x, cy - y, op);
        return;
    }
    if (y == *lasty)
        return;
    *lasty = y;
    if (!x)
        return;                 /* both dots on the same pixel */
    am_dot(m, cx + x, cy - y, AM_TOGGLE);
    am_dot(m, cx - x, cy - y, AM_TOGGLE);
    if (y) {
        am_dot(m, cx + x, cy + y, AM_TOGGLE);
        am_dot(m, cx - x, cy + y, AM_TOGGLE);
    }
}

/* the steps of gfx_ellipse_trace() (lxa_graphics.c); returns their number */
static int am_ellipse(const struct areamask *m, int cx, int cy, int a, int b, int dots, int op)
{
    int64_t a2, b2, f = 0;
    int x, y = 0, lasty = -1, steps = 0;

    if (a < 0) a = -a;
    if (b < 0) b = -b;
    if (a == 0 || b == 0) {
        /* a dot or a straight line: outline only */
        for (y = dots ? -1 : b; y >= 0; y--)
            for (x = a; x >= 0; x--)
                am_ellipse_point(m, cx, cy, x, y, dots, op, &lasty);
        return a + b + 1;
    }
    a2 = (int64_t)a * a;
    b2 = (int64_t)b * b;
    x = a;
    for (;;) {
        int64_t fn, fw, fd, an, aw, ad, best = 0;
        int choice = 0;

        steps++;
        am_ellipse_point(m, cx, cy, x, y, dots, op, &lasty);
        if (x == 0 && y == b)
            return steps;
        fn = f + a2 * (2 * y + 1);          /* (x, y+1)   */
        fw = f - b2 * (2 * x - 1);          /* (x-1, y)   */
        fd = fn - b2 * (2 * x - 1);         /* (x-1, y+1) */
        an = fn < 0 ? -fn : fn;
        aw = fw < 0 ? -fw : fw;
        ad = fd < 0 ? -fd : fd;
        /* up, diagonal, left; the first minimum wins */
        if (y < b) {
            choice = 1;
            best = an;
        }
        if (x > 0 && y < b && (!choice || ad < best)) {
            choice = 2;
            best = ad;
        }
        if (x > 0 && (!choice || aw < best))
            choice = 3;
        if (choice == 1) {
            y++;
            f = fn;
        } else if (choice == 2) {
            x--;
            y++;
            f = fd;
        } else {
            x--;
            f = fw;
        }
    }
}

/* op 0: edge dots, 1: full edges, 2: ellipses */
static void am_walk(const struct areamask *m, uint32_t v, uint32_t f, int count, int op, int dotop,
                    uint64_t *ns)
{
    int firstx = 0, firsty = 0, lastx = 0, lasty = 0, open = 0, dots = op == 0, len = 0, steps = 0;

    while (count > 0) {
        int flag = m68k_read_memory_8(f), x = word_at(v), y = word_at(v + 2);

        if (flag == 3) {                    /* GFX_AREA_ELLIPSE: centre, radii */
            if (count < 2)
                break;
            if (open && op != 2)
                len += am_line(m, lastx, lasty, firstx, firsty, dots, dotop);
            open = 0;
            if (op != 1)
                steps += am_ellipse(m, x, y, word_at(v + 4), word_at(v + 6), dots, dotop);
            v += 8;
            f += 2;
            count -= 2;
            continue;
        }
        if (flag == 0) {                    /* GFX_AREA_MOVE */
            if (open && op != 2)
                len += am_line(m, lastx, lasty, firstx, firsty, dots, dotop);
            firstx = x;
            firsty = y;
            open = 1;
        } else if (op != 2)
            len += am_line(m, lastx, lasty, x, y, dots, dotop);
        lastx = x;
        lasty = y;
        v += 4;
        f++;
        count--;
    }
    if (open && op != 2)
        len += am_line(m, lastx, lasty, firstx, firsty, dots, dotop);
    if (ns)
        *ns += (uint64_t)len * AREA_DOT_NS + (uint64_t)steps * AREA_STEP_NS;
}

/* 0 mask buffer, 1-4 minx miny maxx maxy, 5 first word column, 6 bytes per
 * row, 7 VctrTbl, 8 FlagTbl, 9 count, 10 leave out the outline pixels */
void gfxhost_areamask(uint32_t args)
{
    struct areamask m = { ARG(0), SARG(1), SARG(2), SARG(3), SARG(4), SARG(5), SARG(6) };
    uint32_t v = ARG(7), f = ARG(8), size = (uint32_t)(m.bpr * (m.maxy - m.miny + 1));
    int count = SARG(9);
    uint64_t ns = 0;

    for (uint32_t i = 0; i < size; i += 2)
        m68k_write_memory_16(m.buf + i, 0);
    am_walk(&m, v, f, count, 0, AM_SET, NULL);
    /* fill: each pixel is the parity of the dots from the right up to it */
    for (int y = m.miny; y <= m.maxy; y++) {
        uint32_t a = m.buf + (uint32_t)((y - m.miny) * m.bpr);
        int st = 0;

        for (int i = m.bpr - 2; i >= 0; i -= 2) {
            unsigned w = m68k_read_memory_16(a + i);

            w ^= w << 1;
            w ^= w << 2;
            w ^= w << 4;
            w ^= w << 8;
            w = (w ^ (st ? 0xffff : 0)) & 0xffff;
            st = (w & 0x8000) != 0;
            m68k_write_memory_16(a + i, w);
        }
    }
    am_walk(&m, v, f, count, 2, AM_SET, &ns);
    am_walk(&m, v, f, count, 1, AM_SET, &ns);
    if (ARG(10)) {
        am_walk(&m, v, f, count, 2, AM_CLEAR, NULL);
        am_walk(&m, v, f, count, 1, AM_CLEAR, NULL);
    }
    charge_ns(AREA_NS + ns + (uint64_t)(size / 2) * 1500u);
}

/*
 * Flood(): the pixels connected to the seed (left, right, up, down) that are
 * not the outline pen (mode 0) or have the seed's colour.  0 RastPort,
 * 1 cleared mask, 2 bytes per row, 3 width, 4 height, 5 x, 6 y, 7 pen,
 * 8 fill while the colour is the pen.
 */
uint32_t gfxhost_floodmask(uint32_t args)
{
    uint32_t rp = ARG(0), mask = ARG(1), bpr = ARG(2), pen = ARG(7), same = ARG(8), first;
    int w = SARG(3), h = SARG(4), n = 0;
    uint32_t *stack, dots = 0;
    uint8_t *seen;

    first = pixel_rw(rp, SARG(5), SARG(6), 1);
    if (first == (uint32_t)-2 || w <= 0 || h <= 0)
        return 0;
    /* every pixel is pushed once at most */
    stack = malloc(sizeof(*stack) * (size_t)w * h);
    seen = calloc((size_t)w, (size_t)h);
    if (!stack || !seen) {
        free(stack);
        free(seen);
        return 0;
    }
    if ((first == pen) == (same != 0)) {
        stack[n++] = (uint32_t)(SARG(6) * w + SARG(5));
        seen[stack[0]] = 1;
    }
    while (n) {
        static const int step[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
        uint32_t at = stack[--n], a;
        int x = (int)(at % (uint32_t)w), y = (int)(at / (uint32_t)w);

        a = mask + (uint32_t)y * bpr + (x >> 3);
        m68k_write_memory_8(a, m68k_read_memory_8(a) | (0x80 >> (x & 7)));
        dots++;
        for (int i = 0; i < 4; i++) {
            int nx = x + step[i][0], ny = y + step[i][1];

            if (nx < 0 || ny < 0 || nx >= w || ny >= h || seen[ny * w + nx])
                continue;
            seen[ny * w + nx] = 1;
            if ((pixel_rw(rp, nx, ny, 1) == pen) == (same != 0))
                stack[n++] = (uint32_t)(ny * w + nx);
        }
    }
    free(stack);
    free(seen);
    charge_ns(dots * per_plane(rp, FLOOD_NS, FLOOD_LAYER_NS, FLOOD_PLANE_NS));
    return 1;
}
