/*
 * lxa_cia.c - the timers and clocks of the two CIA chips.
 *
 * Music players and other programs that need an exact tempo take a timer
 * from ciaa.resource or ciab.resource, set its latch and get an interrupt
 * at each underflow: CIA-A interrupts at level 2 (INTREQ PORTS), CIA-B at
 * level 6 (EXTER).  The timers count the E clock, a fifth of the colour
 * clock (probe exec/ciatimer).  The time of day counters count frames
 * (CIA-A) and raster lines (CIA-B).  The ports and the serial register are
 * not emulated and read 0xFF: no button pressed, nothing connected.
 *
 * Times are nanoseconds of lxa's clock, see lxa_custom.c.
 */
#include "lxa_internal.h"
#include "lxa_memmap.h"
#include "lxa_vclock.h"
#include "lxa_audio.h"

#define CR_START   0x01
#define CR_ONESHOT 0x08
#define CR_LOAD    0x10
#define CRB_IN_A   0x40     /* timer B counts the underflows of timer A */

typedef struct {
    uint16_t latch, count;  /* count: while it stands still */
    uint8_t  cr;
    uint64_t next;          /* underflow, while it runs */
} cia_timer_t;

static struct {
    cia_timer_t t[2];
    uint8_t  icr, mask;     /* requests and enabled bits */
    uint32_t tod_offset, tod_latch;
    bool     tod_latched;
} g_cia[2];

static uint64_t cia_now(void)
{
    return vclock_now_us() * 1000u;
}

/* n E clocks of a timer (or underflows of timer A) in nanoseconds */
static uint64_t cia_ns(int c, int t, uint64_t n)
{
    if (t && (g_cia[c].t[1].cr & CRB_IN_A))
        n *= (uint64_t)g_cia[c].t[0].latch + 1u;
    return n * 5000000000ull / (g_ntsc ? 3579545u : 3546895u);
}

void cia_reset(void)
{
    memset(g_cia, 0, sizeof(g_cia));
    for (int c = 0; c < 2; c++)
        for (int t = 0; t < 2; t++)
            g_cia[c].t[t].latch = g_cia[c].t[t].count = 0xffff;
}

/* the timers up to now; the INTREQ bits of the chips that interrupt */
uint16_t cia_update(void)
{
    uint16_t req = 0;

    for (int c = 0; c < 2; c++) {
        for (int i = 0; i < 2; i++) {
            cia_timer_t *t = &g_cia[c].t[i];
            uint64_t now;

            if (!(t->cr & CR_START) || (now = cia_now()) < t->next)
                continue;
            g_cia[c].icr |= (uint8_t)(1u << i);
            if (t->cr & CR_ONESHOT) {
                t->cr &= (uint8_t)~CR_START;
                t->count = t->latch;
            } else {
                uint64_t step = cia_ns(c, i, (uint64_t)t->latch + 1u);
                t->next += ((now - t->next) / step + 1u) * step;
            }
        }
        if (g_cia[c].icr & g_cia[c].mask)
            req |= c ? INTREQ_EXTER : INTREQ_PORTS;
    }
    return req;
}

/* when the next enabled timer of the chips in `intena` is due */
uint64_t cia_next(uint16_t intena)
{
    uint64_t next = UINT64_MAX;

    for (int c = 0; c < 2; c++) {
        if (!(intena & (c ? INTREQ_EXTER : INTREQ_PORTS)))
            continue;
        for (int i = 0; i < 2; i++)
            if ((g_cia[c].t[i].cr & CR_START) && (g_cia[c].mask & (1u << i)) && g_cia[c].t[i].next < next)
                next = g_cia[c].t[i].next;
    }
    return next;
}

static uint16_t cia_count(int c, int i)
{
    cia_timer_t *t = &g_cia[c].t[i];
    uint64_t now = cia_now(), n;

    if (!(t->cr & CR_START))
        return t->count;
    n = t->next > now ? (t->next - now) / cia_ns(c, i, 1) : 0;
    return n > 0xffff ? 0xffff : (uint16_t)n;
}

static uint32_t cia_tod(int c)
{
    uint64_t rate = c ? (g_ntsc ? 15734u : 15625u) : (g_ntsc ? 60u : 50u);

    return (uint32_t)(vclock_now_us() / 1000u * rate / 1000u);
}

/* the chip at an address: A12 low is CIA-A (odd bytes), A13 low CIA-B (even) */
static int cia_select(uint32_t address)
{
    if (!(address & 0x1000) && (address & 1))
        return 0;
    if (!(address & 0x2000) && !(address & 1))
        return 1;
    return -1;
}

uint8_t cia_read(uint32_t address)
{
    int c = cia_select(address), reg = (address >> 8) & 15;
    uint8_t v;
    uint32_t tod;

    if (c < 0)
        return 0xff;
    switch (reg) {
        case 0x4: case 0x6:
            paula_audio_update();
            return (uint8_t)cia_count(c, (reg - 4) >> 1);
        case 0x5: case 0x7:
            paula_audio_update();
            return (uint8_t)(cia_count(c, (reg - 4) >> 1) >> 8);
        case 0x8: case 0x9: case 0xa:
            tod = g_cia[c].tod_latched ? g_cia[c].tod_latch : cia_tod(c) + g_cia[c].tod_offset;
            if (reg == 0xa) {           /* held until the low byte is read */
                g_cia[c].tod_latch = tod;
                g_cia[c].tod_latched = true;
            } else if (reg == 0x8)
                g_cia[c].tod_latched = false;
            return (uint8_t)(tod >> ((reg - 8) * 8));
        case 0xd:
            paula_audio_update();
            v = g_cia[c].icr;
            if (v & g_cia[c].mask)
                v |= 0x80;
            g_cia[c].icr = 0;
            return v;
        case 0xe: case 0xf:
            paula_audio_update();
            return g_cia[c].t[reg - 0xe].cr;
        default:
            return 0xff;
    }
}

void cia_write(uint32_t address, uint8_t value)
{
    int c = cia_select(address), reg = (address >> 8) & 15, i;
    cia_timer_t *t;
    uint32_t tod;

    if (c < 0)
        return;
    paula_audio_update();
    switch (reg) {
        case 0x4: case 0x6:
            t = &g_cia[c].t[(reg - 4) >> 1];
            t->latch = (uint16_t)((t->latch & 0xff00) | value);
            return;
        case 0x5: case 0x7:
            i = (reg - 4) >> 1;
            t = &g_cia[c].t[i];
            t->latch = (uint16_t)((t->latch & 0x00ff) | (value << 8));
            if (!(t->cr & CR_START))
                t->count = t->latch;
            if (t->cr & CR_ONESHOT) {   /* starts with the high byte */
                t->cr |= CR_START;
                t->next = cia_now() + cia_ns(c, i, (uint64_t)t->latch + 1u);
            }
            break;
        case 0x8: case 0x9: case 0xa:
            tod = cia_tod(c) + g_cia[c].tod_offset;
            tod = (tod & ~(0xffu << ((reg - 8) * 8))) | ((uint32_t)value << ((reg - 8) * 8));
            g_cia[c].tod_offset = tod - cia_tod(c);
            return;
        case 0xd:
            if (value & 0x80)
                g_cia[c].mask |= value & 0x1f;
            else
                g_cia[c].mask &= (uint8_t)~value;
            break;
        case 0xe: case 0xf:
            i = reg - 0xe;
            t = &g_cia[c].t[i];
            t->count = (value & CR_LOAD) ? t->latch : cia_count(c, i);
            t->cr = value & (uint8_t)~CR_LOAD;
            if (t->cr & CR_START)
                t->next = cia_now() + cia_ns(c, i, (uint64_t)t->count + 1u);
            break;
        default:
            return;
    }
    lxa_irq_changed();
}
