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
#include <stdint.h>
#include "m68k.h"
#include "lxa_vclock.h"
#include "lxa_gfxhost.h"

#define ARG(n)   m68k_read_memory_32(args + 4 * (n))
#define SARG(n)  ((int32_t)ARG(n))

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
