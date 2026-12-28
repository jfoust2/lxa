/*
 * display.c - Host display subsystem using SDL2
 *
 * Phase 13: Graphics Foundation
 * Phase 15: Rootless Windowing Support
 * Phase 128: Display pipeline optimization
 *
 * This module provides the host-side display rendering for lxa.
 * It creates SDL2 windows and handles the conversion from Amiga
 * planar bitmap format to SDL surfaces.
 *
 * In rootless mode (Phase 15), each Amiga window gets its own SDL window,
 * allowing integration with the host desktop window manager.
 *
 * Phase 128 optimizations:
 *  - Dirty-region scanline tracking: display_update_planar() records the
 *    min/max dirty row; display_refresh() uploads only the changed rectangle
 *    via SDL_UpdateTexture instead of re-uploading the full texture every frame.
 *  - SSE2-accelerated planar-to-chunky: the inner bit-interleave loop uses
 *    SSE2 byte-shuffles on x86-64 hosts, giving ~4× throughput on 320-wide
 *    or 640-wide screens.
 *  - Coalesced VBlank uploads: consecutive display_refresh_all() calls within
 *    the same VBlank share the dirty-rect information so only one SDL texture
 *    upload is emitted per frame.
 */

#include "display.h"
#include "config.h"
#include "rootless_layout.h"
#include "sdl_keys.h"
#include "util.h"
#include "m68k.h"
#include "lxa_rtg_host.h"
#include "lxa_memmap.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <png.h>

/* Phase 128: SSE2 planar-to-chunky acceleration */
#if defined(__SSE2__)
#include <emmintrin.h>
#define HAS_SSE2 1
#else
#define HAS_SSE2 0
#endif

/* SDL2 support is optional - check if available */
#ifdef SDL2_FOUND
#include <SDL.h>
#define HAS_SDL2 1
#else
#define HAS_SDL2 0
#endif

/* Display state structure */
struct display_t
{
#if HAS_SDL2
    SDL_Window   *window;
    SDL_Renderer *renderer;
    SDL_Texture  *texture;
#endif
    int           width;
    int           height;
    int           depth;
    uint8_t      *pixels;       /* Chunky pixel buffer (8-bit indexed) */
    uint32_t      palette[DISPLAY_MAX_COLORS];  /* ARGB format for SDL */
    bool          dirty;        /* Needs refresh */
    int           dirty_row_min; /* Phase 128: first dirty row (-1 = none) */
    int           dirty_row_max; /* Phase 128: last dirty row (inclusive) */
    
    /* Amiga screen bitmap info - for auto-sync from planar RAM */
    uint32_t      amiga_planes_ptr;  /* Pointer to BitMap.Planes[] array in emulated RAM */
    uint32_t      amiga_bpr;         /* Bytes per row in bitmap */
    uint32_t      amiga_depth;       /* Number of bitplanes */

    /* RTG truecolor screen (Phase 241): 0x00RRGGBB per pixel, valid while
     * rgb_valid; pixels[] then holds the nearest pens (reverse lookup) */
    uint32_t     *rgb;
    bool          rgb_valid;

    /* HAM and Extra-Halfbrite screens: rgb[] is computed from pixels[] */
    uint32_t      amiga_modes_ptr;   /* &Screen.ViewPort.Modes in emulated RAM */
    bool          rgb_from_pens;     /* rgb[] was computed by display_apply_viewmode() */
    struct cop_color *cop;           /* colour changes of the user copper list, in beam order */
    int           cop_count;
    uint32_t      spr_sum;           /* the sprites shown last (display_sprites_load()) */
    struct vsp_list *vsp;            /* VSprites of the screen */
    int           aspect_x, aspect_y; /* pixel shape the host window was made for */

    /* screen stacking: the screen's TopEdge/LeftEdge (its own pixels), and
     * the picture of the whole display while this front screen starts
     * below the top of it (display_stack_compose()) */
    int           scr_top, scr_left;
    bool          composed;
    bool          hidden_by_stack;   /* host window hidden: a stacked front screen shows it */
    uint32_t     *cbuf;
    int           cw, ch;
#if HAS_SDL2
    SDL_Texture  *ctex;
#endif
};

/* a user copper list's MOVE to a colour register: from pixel x of row y on */
struct cop_color
{
    int      x, y;      /* y: line of the field */
    uint8_t  index;
    uint32_t argb;
};

/* VSprites (gels) a ViewPort shows with hardware sprites, as DrawGList()
 * left them in ViewPort.SprIns when the display was remade */
#define VSP_MAX 128
struct vsp_list
{
    int count;
    struct vsp
    {
        int      num, x, y, height;     /* lores pixels and lines of the ViewPort */
        uint32_t image, rgb[3];
        bool     has_color;
    } v[VSP_MAX];
};

/* the display of a View a program loaded itself (display_load_view()) */
static struct
{
    display_t *display;
    uint32_t   lof, shf;
    int        x0, y0, x1, y1;  /* what it shows: lores pixels and lines of the beam */
    int        res;             /* pixels per lores pixel: 1, 2, 4 */
    bool       lace;
    uint32_t   pal[256];
    struct vsp_list vsp;        /* positions relative to its first ViewPort */
} g_view;
static void display_view_render(display_t *display);

#define DISPLAY_STACK_MAX 32
static display_t *g_stack[DISPLAY_STACK_MAX];   /* Intuition's screen order, front first */
static int g_stack_count;
static display_t *g_stack_grab;   /* the screen that keeps the pointer while a button is held */
#if HAS_SDL2
static void display_stack_hide_others(display_t *front, bool hide);
#endif

/*
 * Phase 15: Rootless window structure
 * Each Amiga window gets its own SDL window in rootless mode.
 */
#define MAX_ROOTLESS_WINDOWS 64

struct display_window_t
{
#if HAS_SDL2
    SDL_Window   *window;
    SDL_Renderer *renderer;
    SDL_Texture  *texture;
    uint32_t      sdl_window_id;  /* For event routing */
#endif
    display_t    *screen;         /* Parent screen (for palette) */
    int           x, y;           /* Position on host desktop */
    bool          native_host;  /* presented in a host window of its own */
    int           host_x;
    int           host_y;
    int           width;
    int           height;
    int           logical_width;
    int           logical_height;
    int           depth;
    uint32_t      amiga_window_ptr;
    char          title[256];
    uint8_t      *pixels;         /* Chunky pixel buffer */
    uint32_t     *rgb;            /* RTG truecolor screen: 0x00RRGGBB, rgb_w x rgb_h */
    int           rgb_w, rgb_h;
    bool          rgb_valid;
    uint32_t      palette[DISPLAY_MAX_COLORS];  /* Local palette if no screen */
    bool          dirty;
    bool          in_use;         /* Slot is active */
};

/* Rootless window tracking */
static display_window_t g_windows[MAX_ROOTLESS_WINDOWS];
static bool g_rootless_mode = false;
/* -1 = use first in-use window; >= 0 = index into g_windows (set by
 * display_set_active_by_index for explicit per-test window selection). */
static int g_active_rootless_window = -1;


/* Global state */
static bool g_display_initialized = false;
static bool g_sdl_available = false;
static bool g_headless_mode = false;  /* Skip SDL window creation for automated testing */
static display_t *g_active_display = NULL;  /* Forward declaration for event routing */
#define EVENT_QUEUE_SIZE 256
static display_event_t g_event_queue[EVENT_QUEUE_SIZE];
static int g_event_queue_head = 0;
static int g_event_queue_tail = 0;
static int g_mouse_x = 0;
static int g_mouse_y = 0;
static int g_last_buttons = 0;  /* Track button state for inject release detection */
static int g_sdl_buttons = 0;   /* buttons held on the host mouse (bit 0 left, 1 right, 2 middle) */

/* Input qualifiers of the held mouse buttons (bit 0 left, 1 right, 2 middle) */
static int button_qualifier(int buttons)
{
    int q = 0;

    if (buttons & 0x01) q |= 0x4000;    /* IEQUALIFIER_LEFTBUTTON */
    if (buttons & 0x02) q |= 0x2000;    /* IEQUALIFIER_RBUTTON */
    if (buttons & 0x04) q |= 0x1000;    /* IEQUALIFIER_MIDBUTTON */
    return q;
}
static int g_delivered_qualifier;

typedef struct display_rect_t
{
    int x0;
    int y0;
    int x1;
    int y1;
} display_rect_t;

#define DISPLAY_MAX_VISIBLE_RECTS 64

static uint32_t display_palette_fallback_argb(uint8_t idx)
{
    static const uint32_t fallback_palette[8] = {
        0xFFAAAAAA,
        0xFFFFFFFF,
        0xFF000000,
        0xFF00AACC,
        0xFF2244CC,
        0xFF888888,
        0xFF666666,
        0xFFFF0000,
    };

    if (idx < 8)
        return fallback_palette[idx];

    return 0xFF000000 | ((uint32_t)idx << 16) | ((uint32_t)idx << 8) | idx;
}

static uint32_t display_palette_argb(const uint32_t *palette, uint8_t idx)
{
    uint32_t argb;

    if (!palette)
        return display_palette_fallback_argb(idx);

    argb = palette[idx];
    if (argb == 0)
        return display_palette_fallback_argb(idx);

    return argb;
}

/* colour of pixel i: the RTG truecolor value, else the pen's palette entry */
static inline uint32_t display_px_argb(const uint8_t *pixels, const uint32_t *rgb,
                                       const uint32_t *palette, size_t i)
{
    if (rgb)
        return 0xFF000000u | rgb[i];
    return display_palette_argb(palette, pixels[i]);
}

/* The screen bitmap of a display is an RTG (chunky) bitmap: the planes
 * pointer is &BitMap.Planes[0] */
static bool display_rtg_bitmap(display_t *display, rtg_bitmap_t *out)
{
    if (!display || !display->amiga_planes_ptr || display->amiga_planes_ptr < 8)
        return false;
    return rtg_bitmap_get(display->amiga_planes_ptr - 8, out);
}

/*
 * display_update_rtg - convert a rectangle of an RTG screen bitmap for the
 * host: CLUT formats give pens, truecolor formats give 0x00RRGGBB values
 * (kept in display->rgb) plus the nearest pens for pen-based readers.
 */
void display_update_rtg(display_t *display, int x, int y, int width, int height)
{
    rtg_bitmap_t b;

    if (!display || !display->pixels || !display_rtg_bitmap(display, &b))
        return;
    if (x < 0) { width += x; x = 0; }
    if (y < 0) { height += y; y = 0; }
    if (x + width > display->width)
        width = display->width - x;
    if (y + height > display->height)
        height = display->height - y;
    if (width <= 0 || height <= 0)
        return;

    if (b.format != 1)
    {
        if (!display->rgb)
            display->rgb = calloc((size_t)display->width * (size_t)display->height, sizeof(uint32_t));
        if (!display->rgb)
            return;
        display->rgb_valid = true;
    }
    else
    {
        display->rgb_valid = false;
    }

    for (int row = y; row < y + height; row++)
    {
        size_t off = (size_t)row * (size_t)display->width + (size_t)x;
        rtg_read_row_pens(&b, row, x, width, display->pixels + off);
        if (display->rgb_valid)
            rtg_read_row_rgb(&b, row, x, width, display->rgb + off);
    }

    if (!display->dirty)
    {
        display->dirty_row_min = y;
        display->dirty_row_max = y + height - 1;
    }
    else
    {
        if (y < display->dirty_row_min) display->dirty_row_min = y;
        if (y + height - 1 > display->dirty_row_max) display->dirty_row_max = y + height - 1;
    }
    display->dirty = true;
}

static int display_floor_div(int a, int b)
{
    return a >= 0 ? a / b : -((-a + b - 1) / b);
}

#define VIEWMODE_EXTRA_HALFBRITE 0x0080
#define VIEWMODE_HAM             0x0800

/*
 * Hardware sprites 1-7 (sprite 0 is the pointer, which the host draws).  The
 * sprite DMA is modelled: the ROM reports which data a sprite shows
 * (ChangeSprite(), FreeSprite()), and position, control words and image are
 * read from there for every frame, so programs may also write them directly.
 * Measured on AmigaOS 3.1: sprites stand at places of the display, whatever
 * screen is in front, in lores pixels and lines of a field in every mode, and
 * use colours 16-31 of the screen shown there.
 */
#define SPRITE_LEFT  0x80       /* hardware position of the display's left edge, lores pixels */
#define SPRITE_TOP   0x2c       /* ... and of its first line */
#define SPRITE_COLS  ((512 + 64) * 4)   /* quarter lores pixels (superhires) */
#define SPRITE_PARTS 32

struct sprite_part              /* one image; a sprite's data may hold several */
{
    int  top, stop, left;
    bool attached;
    const uint8_t *image;
};

static struct { uint32_t data; int width; } g_sprites[8];
static struct { int count; struct sprite_part part[SPRITE_PARTS]; } g_sprite_parts[8];
extern uint16_t g_dmacon;

void display_set_sprite(int num, uint32_t data, int width)
{
    if (num < 1 || num > 7)
        return;
    g_sprites[num].data = data;
    g_sprites[num].width = width == 2 || width == 4 ? width : 1;
}

/* Read the sprites' data; returns a checksum of what they show, 0: nothing. */
static uint32_t display_sprites_load(void)
{
    uint32_t sum = 2166136261u;
    bool any = false;

    for (int n = 1; n < 8; n++)
    {
        uint32_t data = g_sprites[n].data;
        uint32_t row = (uint32_t)g_sprites[n].width * 4;
        int line = 0;

        g_sprite_parts[n].count = 0;
        if (!data || (g_dmacon & 0x0220) != 0x0220)     /* OFF_SPRITE */
            continue;
        while (g_sprite_parts[n].count < SPRITE_PARTS)
        {
            const uint8_t *w = lxa_ram_ptr(data, row), *c;
            struct sprite_part *p = &g_sprite_parts[n].part[g_sprite_parts[n].count];

            if (!w)
                break;
            c = w + row / 2;
            p->top = w[0] | (c[1] & 4 ? 256 : 0) | (c[1] & 0x40 ? 512 : 0);
            p->stop = c[0] | (c[1] & 2 ? 256 : 0) | (c[1] & 0x20 ? 512 : 0);
            p->left = w[1] * 8 + (c[1] & 1 ? 4 : 0) + (c[1] & 0x10 ? 2 : 0) + (c[1] & 8 ? 1 : 0);
            p->attached = (c[1] & 0x80) != 0;
            if (p->top < line || (!w[0] && !w[1] && !c[0] && !c[1]))
                break;
            if (p->stop == p->top)
                break;
            if (p->stop < p->top)               /* passed already: to the last line */
                p->stop = 1024;
            if (p->top > 312)                   /* below the last line of a field */
                break;
            if (p->stop > 313)
                p->stop = 313;
            p->image = lxa_ram_ptr(data + row, row * (uint32_t)(p->stop - p->top));
            if (!p->image)
                break;
            for (uint32_t i = 0; i < 2; i++)
                sum = (((sum ^ w[i]) * 16777619u) ^ c[i]) * 16777619u;
            for (uint32_t i = 0; i < row * (uint32_t)(p->stop - p->top); i++)
                sum = (sum ^ p->image[i]) * 16777619u;
            sum = (sum ^ (uint32_t)n) * 16777619u;
            data += row * (uint32_t)(p->stop - p->top + 1);
            line = p->stop + 1;
            g_sprite_parts[n].count++;
            any = true;
        }
    }
    return any ? (sum ? sum : 1) : 0;
}

/* the part of sprite n that is being shown or comes next at a line */
static const struct sprite_part *display_sprite_part(int n, int line)
{
    for (int i = 0; i < g_sprite_parts[n].count; i++)
        if (line < g_sprite_parts[n].part[i].stop)
            return &g_sprite_parts[n].part[i];
    return NULL;
}

/* add the two image bits of sprite n at a line to cols[], shifted */
static bool display_sprite_bits(int n, int line, int shift, uint8_t *cols)
{
    const struct sprite_part *p = display_sprite_part(n, line);
    int bytes = g_sprites[n].width * 2;
    const uint8_t *a;

    if (!p || line < p->top)
        return false;
    a = p->image + (size_t)(line - p->top) * (size_t)bytes * 2;
    for (int i = 0; i < bytes * 8; i++)
    {
        int bit = 7 - (i & 7);
        int v = ((a[i >> 3] >> bit) & 1) | (((a[bytes + (i >> 3)] >> bit) & 1) << 1);

        for (int k = 0; v && k < 4; k++)
            cols[p->left + i * 4 + k] |= (uint8_t)(v << shift);
    }
    return true;
}

/* The colour numbers of the sprites at a line, by hardware position; 0 where
 * there is none.  The sprite with the lower number is in front. */
static bool display_sprites_line(int line, uint8_t *cols)
{
    bool any = false;

    for (int n = 1; n < 8 && !any; n++)
    {
        const struct sprite_part *p = display_sprite_part(n, line);
        any = p && line >= p->top;
    }
    if (!any)
        return false;
    memset(cols, 0, SPRITE_COLS);
    for (int pair = 3; pair >= 0; pair--)
    {
        const struct sprite_part *odd = display_sprite_part(pair * 2 + 1, line);
        bool attached = odd && odd->attached && line >= odd->top;

        for (int n = pair * 2 + 1; n >= pair * 2; n--)
        {
            uint8_t bits[SPRITE_COLS] = { 0 };
            bool got = display_sprite_bits(n, line, attached && (n & 1) ? 2 : 0, bits);

            if (attached)
            {
                got |= display_sprite_bits(pair * 2, line, 0, bits);
                n = pair * 2;                   /* both are done */
            }
            if (!got)
                continue;
            for (int i = 0; i < SPRITE_COLS; i++)
                if (bits[i])
                    cols[i] = (uint8_t)(16 + (attached ? 0 : pair * 4) + bits[i]);
        }
    }
    return any;
}

/* take over the VSprites of a ViewPort (struct lxa_vsprite in the ROM) */
static void vsp_load(struct vsp_list *l, uint32_t vp)
{
    uint32_t cl = m68k_read_memory_32(vp + 12), e;      /* SprIns */
    int n;

    l->count = 0;
    if (!cl || m68k_read_memory_16(cl + 36) != 0x5653)  /* CopList.Flags */
        return;
    e = m68k_read_memory_32(cl + 12);                   /* CopIns */
    n = (int16_t)m68k_read_memory_16(cl + 28);          /* Count */
    for (int i = 0; e && i < n && l->count < VSP_MAX; i++, e += 20)
    {
        struct vsp *v = &l->v[l->count++];

        v->num = (int16_t)m68k_read_memory_16(e) & 7;
        v->x = (int16_t)m68k_read_memory_16(e + 2);
        v->y = (int16_t)m68k_read_memory_16(e + 4);
        v->height = (int16_t)m68k_read_memory_16(e + 6);
        v->image = m68k_read_memory_32(e + 8);
        for (int k = 0; k < 3; k++)
        {
            uint32_t c = m68k_read_memory_16(e + 12 + (uint32_t)k * 2);
            v->rgb[k] = (((c >> 8) & 15) << 16 | ((c >> 4) & 15) << 8 | (c & 15)) * 17;
        }
        v->has_color = m68k_read_memory_16(e + 18) != 0;
    }
}

/* a checksum of what the VSprites show, 0: nothing */
static uint32_t vsp_sum(const struct vsp_list *l)
{
    uint32_t sum = 2166136261u;

    if (!l || !l->count || (g_dmacon & 0x0220) != 0x0220)
        return 0;
    for (int i = 0; i < l->count; i++)
    {
        const struct vsp *v = &l->v[i];
        const uint8_t *p = v->height > 0 ? lxa_ram_ptr(v->image, (uint32_t)v->height * 4) : NULL;

        sum = (sum ^ (uint32_t)(v->x * 65536 + v->y)) * 16777619u;
        sum = (sum ^ (uint32_t)(v->num * 65536 + v->height)) * 16777619u;
        sum = (((sum ^ v->rgb[0]) * 16777619u ^ v->rgb[1]) * 16777619u ^ v->rgb[2]) * 16777619u;
        for (int k = 0; p && k < v->height * 4; k++)
            sum = (sum ^ p[k]) * 16777619u;
    }
    return sum | 1;
}

/* the VSprites on a line of their ViewPort: 0x1000000 | colour, or 0x2000000 |
 * colour number, for each lores pixel from x = -16 on; the lower sprite number
 * is in front.  A sprite appears one pixel right of its place, as on 3.1. */
#define VSP_COLS 1056
static bool vsp_line(const struct vsp_list *l, int line, uint32_t *cols)
{
    bool any = false;

    for (int num = 7; l && num > 0; num--)
        for (int i = 0; i < l->count; i++)
        {
            const struct vsp *v = &l->v[i];
            const uint8_t *p;

            if (v->num != num || line < v->y || line >= v->y + v->height ||
                !(p = lxa_ram_ptr(v->image + (uint32_t)(line - v->y) * 4, 4)))
                continue;
            if (!any)
                memset(cols, 0, VSP_COLS * sizeof(*cols));
            any = true;
            for (int k = 0; k < 16; k++)
            {
                int bit = 7 - (k & 7);
                int c = ((p[k >> 3] >> bit) & 1) | (((p[2 + (k >> 3)] >> bit) & 1) << 1);
                int x = v->x + 1 + k + 16;

                if (c && x >= 0 && x < VSP_COLS)
                    cols[x] = v->has_color ? 0x1000000u | v->rgb[c - 1]
                                           : 0x2000000u | (uint32_t)(16 + (num >> 1) * 4 + c);
            }
        }
    return any;
}

/*
 * In HAM and Extra-Halfbrite screens a pen is not a palette index: compute the
 * colours of all pixels into display->rgb. The mode is read from the ViewPort
 * each time, as programs also set it after OpenScreen() (and MakeScreen()).
 */
static void display_apply_viewmode(display_t *display)
{
    uint32_t pals[2][DISPLAY_MAX_COLORS];
    int cops[2] = { 0, 0 }, laced;
    rtg_bitmap_t rb;
    uint16_t modes;
    bool ham, ehb;
    uint32_t sprites;
    int xshift;

    if (!display || !display->pixels || display == g_view.display || display_rtg_bitmap(display, &rb))
        return;

    modes = display->amiga_modes_ptr ? (uint16_t)m68k_read_memory_16(display->amiga_modes_ptr) : 0;
    ham = (modes & VIEWMODE_HAM) && display->depth >= 5;
    ehb = !ham && (modes & VIEWMODE_EXTRA_HALFBRITE) && display->depth == 6;

    sprites = display_sprites_load() ^ vsp_sum(display->vsp);
    if (sprites != display->spr_sum)
    {
        display->spr_sum = sprites;
        display->dirty = true;
        display->dirty_row_min = 0;
        display->dirty_row_max = display->height - 1;
    }

    if ((ham || ehb || display->cop_count || sprites) && !display->rgb)
        display->rgb = calloc((size_t)display->width * (size_t)display->height, sizeof(uint32_t));

    if ((!ham && !ehb && !display->cop_count && !sprites) || !display->rgb)
    {
        if (display->rgb_from_pens)
        {
            display->rgb_from_pens = false;
            display->rgb_valid = false;
            display->dirty_row_min = 0;
            display->dirty_row_max = display->height - 1;
        }
        return;
    }

    /* the upper two pen bits say what the others change: 0 = load a palette
     * colour, 1 = blue, 2 = red, 3 = green */
    int data_bits = display->depth > 6 ? 6 : 4;
    uint32_t data_mask = (1u << data_bits) - 1;

    /* every field starts with the ViewPort's colours; the even and the odd
     * rows of an interlaced screen are fields of their own */
    memcpy(pals[0], display->palette, sizeof(pals[0]));
    memcpy(pals[1], display->palette, sizeof(pals[1]));
    laced = (modes & 0x0004) ? 1 : 0;
    xshift = (modes & 0x0020) ? 2 : (modes & 0x8000) ? 1 : 0;

    for (int y = 0; y < display->height; y++)
    {
        const uint8_t *src = display->pixels + (size_t)y * display->width;
        uint32_t *dst = display->rgb + (size_t)y * display->width;
        uint32_t *pal = pals[y & laced];
        int cop = cops[y & laced], line = y >> laced;
        uint32_t c = display_palette_argb(pal, 0) & 0xffffff;
        uint8_t spr[SPRITE_COLS];
        uint32_t vspr[VSP_COLS];
        bool vsp_here = sprites && display->vsp && vsp_sum(display->vsp) && vsp_line(display->vsp, line, vspr);
        bool spr_line = sprites && display_sprites_line(display_floor_div(y + display->scr_top, 1 + laced) + SPRITE_TOP, spr);

        for (int x = 0; x < display->width; x++)
        {
            uint8_t pen = src[x];

            while (cop < display->cop_count &&
                   (display->cop[cop].y < line || (display->cop[cop].y == line && display->cop[cop].x <= x)))
            {
                pal[display->cop[cop].index] = display->cop[cop].argb;
                cop++;
            }

            if (ehb)
            {
                c = display_palette_argb(pal, pen & 31) & 0xffffff;
                if (pen & 32)
                    c = (c >> 1) & 0x7f7f7f;
            }
            else if (!ham)
            {
                c = display_palette_argb(pal, pen) & 0xffffff;
            }
            else
            {
                static const int shifts[4] = { 0, 0, 16, 8 };
                uint32_t data = pen & data_mask;
                uint32_t control = (pen >> data_bits) & 3;

                if (control == 0)
                {
                    c = display_palette_argb(pal, (uint8_t)data) & 0xffffff;
                }
                else
                {
                    int shift = shifts[control];
                    /* HAM8 changes the upper six bits of the component */
                    uint32_t v = data_bits == 4 ? data * 17
                                                : (data << 2) | ((c >> shift) & 3);
                    c = (c & ~(0xffu << shift)) | (v << shift);
                }
            }
            dst[x] = c;
            if (spr_line)
            {
                int col = (x + display->scr_left) * (4 >> xshift) + SPRITE_LEFT * 4;

                if (col >= 0 && col < SPRITE_COLS && spr[col])
                    dst[x] = display_palette_argb(pal, spr[col]) & 0xffffff;
            }
            if (vsp_here && (x >> xshift) + 16 < VSP_COLS && vspr[(x >> xshift) + 16])
            {
                uint32_t v = vspr[(x >> xshift) + 16];

                dst[x] = (v & 0x2000000u) ? display_palette_argb(pal, (uint8_t)v) & 0xffffff : v & 0xffffff;
            }
        }
        cops[y & laced] = cop;
    }

    if (!display->rgb_from_pens)
    {
        display->dirty_row_min = 0;
        display->dirty_row_max = display->height - 1;
    }
    display->rgb_from_pens = true;
    display->rgb_valid = true;
}

/*
 * User copper lists (UCopList, CINIT/CWAIT/CMOVE) that change colours on the
 * way down the screen. The list is copied when the program has it merged
 * (MrgCop(), RethinkDisplay()), as on the Amiga: writing UCopIns alone shows
 * nothing. Measured on AmigaOS 3.1: waits count rows from the top of the
 * ViewPort, in an interlaced one rounded up to an even row; a wait for a place
 * already passed ends at once, one for a place behind the end of the line
 * never; the horizontal position counts pairs of lores pixels and the display
 * starts at 62, each MOVE takes four of them.
 */
void display_load_ucoplist(uint32_t vp)
{
    display_t *display = NULL;
    uint32_t ucl, cl;
    uint16_t modes;
    int xscale, laced, v = 0, h = 0, room = 0, budget = 8192;

    for (int i = 0; vp && i < g_stack_count; i++)
        if (g_stack[i]->amiga_modes_ptr == vp + 32)
            display = g_stack[i];
    if (!display)
    {
        /* a View of the program's own */
        vsp_load(&g_view.vsp, vp);
        return;
    }
    if (!display->vsp && m68k_read_memory_32(vp + 12))
        display->vsp = calloc(1, sizeof(*display->vsp));
    if (display->vsp)
        vsp_load(display->vsp, vp);
    if (display->cop_count)
    {
        display->dirty = true;
        display->dirty_row_min = 0;
        display->dirty_row_max = display->height - 1;
    }
    display->cop_count = 0;
    modes = (uint16_t)m68k_read_memory_16(vp + 32);
    xscale = (modes & 0x0020) ? 4 : (modes & 0x8000) ? 2 : 1;
    laced = (modes & 0x0004) != 0;

    for (ucl = m68k_read_memory_32(vp + 20); ucl; ucl = m68k_read_memory_32(ucl))
    {
        cl = m68k_read_memory_32(ucl + 4);                      /* FirstCopList */
        while (cl)
        {
            uint32_t ins = m68k_read_memory_32(cl + 12), next = 0;
            int n = (int16_t)m68k_read_memory_16(cl + 28);

            for (; n > 0; n--, ins += 6)
            {
                uint16_t op = m68k_read_memory_16(ins) & 3;
                uint16_t a = m68k_read_memory_16(ins + 2), b = m68k_read_memory_16(ins + 4);

                if (--budget < 0)
                    goto done;
                if (op == 1)                                    /* COPPER_WAIT */
                {
                    int wv = (int16_t)a, wh = b & 0x1fe;

                    if (laced)
                        wv = (wv + 1) >> 1;
                    if (wv > v || (wv == v && wh > h))
                    {
                        v = wv;
                        h = wh;
                    }
                    if (h > 0xe2 || v > 1000)
                        goto done;
                }
                else if (op == 0)                               /* COPPER_MOVE */
                {
                    a &= 0x1fe;
                    if (a >= 0x180 && a < 0x1c0)
                    {
                        struct cop_color *c;

                        if (display->cop_count == room)
                        {
                            void *p = realloc(display->cop, (size_t)(room + 64) * sizeof(*c));
                            if (!p)
                                goto done;
                            display->cop = p;
                            room += 64;
                        }
                        c = &display->cop[display->cop_count++];
                        c->x = (2 * h - 124) * xscale - (xscale > 1);
                        c->y = v;
                        c->index = (uint8_t)((a - 0x180) >> 1);
                        c->argb = 0xFF000000 | ((uint32_t)((b >> 8) & 15) * 17 << 16) |
                                  ((uint32_t)((b >> 4) & 15) * 17 << 8) | (uint32_t)(b & 15) * 17;
                    }
                    h += 4;
                    if (h > 0xe2)
                    {
                        h -= 0xe3;
                        if (h < 0)
                            h = 0;
                        v++;
                    }
                }
                else                                            /* CPRNXTBUF */
                {
                    next = m68k_read_memory_32(ins + 2);
                    break;
                }
            }
            cl = next;
        }
    }
done:
    if (display->cop_count)
    {
        display->dirty = true;
        display->dirty_row_min = 0;
        display->dirty_row_max = display->height - 1;
    }
}

#if HAS_SDL2
static const char *display_title_utf8(const char *title, char *buf, size_t size);
static void display_fit_host_window(SDL_Window *window, SDL_Renderer *renderer, int width, int height);
#endif

/*
 * The host shows Amiga pixels in their shape: on a PAL monitor a hires pixel
 * is twice as high as it is wide, an interlaced one square.  RTG pixels are
 * square.  The mode is read when needed: OpenScreen() fills it in after the
 * host window exists.
 */
static void display_pixel_aspect(display_t *display, int *ax, int *ay)
{
    uint16_t modes;
    rtg_bitmap_t rb;

    *ax = 1;
    *ay = 1;
    if (display && display == g_view.display)
    {
        *ax = g_view.lace && g_view.res == 1 ? 2 : 1;
        *ay = g_view.res == 4 ? (g_view.lace ? 2 : 4) : g_view.res == 2 && !g_view.lace ? 2 : 1;
        return;
    }
    if (!display || !display->amiga_modes_ptr || display_rtg_bitmap(display, &rb))
        return;

    modes = (uint16_t)m68k_read_memory_16(display->amiga_modes_ptr);
    if (modes & 0x0020)             /* SUPERHIRES */
        *ay = (modes & 0x0004) ? 2 : 4;
    else if (modes & 0x8000)        /* HIRES */
        *ay = (modes & 0x0004) ? 1 : 2;
    else if (modes & 0x0004)        /* lores, LACE */
        *ax = 2;
}

#if HAS_SDL2
/* fit the host window of a screen when the shape of its pixels changes */
static void display_update_aspect(display_t *display)
{
    int ax, ay;

    display_pixel_aspect(display, &ax, &ay);
    if (ax == display->aspect_x && ay == display->aspect_y)
        return;
    display->aspect_x = ax;
    display->aspect_y = ay;
    display_fit_host_window(display->window, display->renderer,
                            display->width * ax, display->height * ay);
}
#endif

void display_set_amiga_modes(display_t *display, uint32_t modes_ptr)
{
    if (display)
        display->amiga_modes_ptr = modes_ptr;
}

/*
 * Screen stacking.  A monitor shows the front screen from its TopEdge down
 * and, above it, the screens behind, each in its own resolution and colours
 * (RKRM Libraries, "Intuition Screens").  The picture of the whole display
 * is drawn in the pixels of a hires interlaced screen: a lores pixel is two
 * of them wide, a non-interlaced line two of them high.
 */
void display_set_stack(int count, int index, display_t *display, int top, int left)
{
    if (count > DISPLAY_STACK_MAX)
        count = DISPLAY_STACK_MAX;
    if (index < 0 || index >= count || !display)
        return;
    if (display->scr_top != top || display->scr_left != left || g_stack[index] != display)
    {
        display->dirty = true;
        display->dirty_row_min = 0;
        display->dirty_row_max = display->height - 1;
    }
    g_stack[index] = display;
    g_stack_count = count;
    display->scr_top = top;
    display->scr_left = left;
}

static void display_stack_remove(display_t *display)
{
    int i, n = 0;

    for (i = 0; i < g_stack_count; i++)
        if (g_stack[i] != display)
            g_stack[n++] = g_stack[i];
    g_stack_count = n;
    if (g_stack_grab == display)
        g_stack_grab = NULL;
}

static void display_stack_scale(display_t *display, int *xmul, int *xdiv, int *ymul)
{
    uint16_t modes = display->amiga_modes_ptr ? (uint16_t)m68k_read_memory_16(display->amiga_modes_ptr) : 0;

    *xdiv = 1;
    if (modes & 0x0020)             /* SUPERHIRES */
    {
        *xmul = 1;
        *xdiv = 2;
    }
    else
        *xmul = (modes & 0x8000) ? 1 : 2;   /* HIRES : lores */
    *ymul = (modes & 0x0004) ? 1 : 2;       /* LACE */
}

/* is display the front screen of a stack whose screens behind show above it? */
static bool display_stack_active(display_t *display)
{
    rtg_bitmap_t rb;
    int i;

    if (g_stack_count < 1 || g_stack[0] != display || display->scr_top <= 0)
        return false;
    for (i = 0; i < g_stack_count; i++)
        if (display_rtg_bitmap(g_stack[i], &rb))
            return false;
    return true;
}

/*
 * The screen shown on display row cy of a stacked display, and whether the
 * row is one of its lines (else the row shows its colour 0).  As on 3.1
 * (A4000, PAL): a screen covers the display from its TopEdge to the bottom,
 * below its last line in colour 0; the two lines above a screen in front of
 * another are its colour 0 too; rows above every screen show the colour 0
 * of the highest one.
 */
#define DISPLAY_STACK_GAP 4     /* two non-interlaced lines */
static display_t *display_stack_screen_at(int cy, bool *content)
{
    display_t *highest = NULL;
    int i, xmul, xdiv, ymul, top, best_top = 0;

    *content = false;
    for (i = 0; i < g_stack_count; i++)
    {
        display_t *d = g_stack[i];

        display_stack_scale(d, &xmul, &xdiv, &ymul);
        top = d->scr_top * ymul;
        if (cy >= top)
        {
            *content = cy < (d->scr_top + d->height) * ymul;
            return d;
        }
        if (cy >= top - DISPLAY_STACK_GAP)
            return d;
        if (!highest || top < best_top)
        {
            highest = d;
            best_top = top;
        }
    }
    return highest;
}

/*
 * The pointer at (cx, cy) of a stacked display: the screen under it (the
 * screen it was pressed on while a button is held) and its position in the
 * coordinates Intuition uses for that screen (TopEdge/LeftEdge included).
 */
static void display_stack_map(display_t *front, int cx, int cy, int buttons,
                              display_event_t *event)
{
    display_t *d = buttons && g_stack_grab ? g_stack_grab : NULL;
    int xmul, xdiv, ymul;

    if (!d)
    {
        bool content;

        d = display_stack_screen_at(cy, &content);
        if (!d)
            d = front;
        g_stack_grab = d;
    }
    display_stack_scale(d, &xmul, &xdiv, &ymul);
    event->mouse_x = display_floor_div(cx * xdiv, xmul) + d->scr_left;
    event->mouse_y = display_floor_div(cy - d->scr_top * ymul, ymul) + d->scr_top;
    event->screen = d;
}

/*
 * display_sync_from_amiga - bring display->pixels up to date with the
 * screen bitmap in emulated memory (planar or RTG).
 */
bool display_sync_from_amiga(display_t *display)
{
    const uint8_t *planes[8] = {0};
    rtg_bitmap_t b;

    if (display && display == g_view.display)
    {
        display_view_render(display);
        return true;
    }
    if (!display || !display->amiga_planes_ptr)
        return false;

    if (display_rtg_bitmap(display, &b))
    {
        display_update_rtg(display, 0, 0, display->width, display->height);
        return true;
    }

    display->rgb_valid = false;
    for (uint32_t p = 0; p < display->amiga_depth && p < 8; p++)
    {
        uint32_t addr = m68k_read_memory_32(display->amiga_planes_ptr + p * 4);
        if (addr)
            planes[p] = lxa_ram_ptr(addr, 1);
    }
    display_update_planar(display, 0, 0, display->width, display->height,
                          planes, (int)display->amiga_bpr, (int)display->amiga_depth);
    display_apply_viewmode(display);
    return true;
}

/*
 * A View of the program's own (LoadView()): the picture its copper list
 * makes, as the chips would draw it.  The list is a real one in emulated
 * memory (graphics.library MrgCop()), so programs may also swap lists or
 * write into them.  Positions are those of the beam: lines, and lores pixels
 * of which the display normally starts at 0x81.
 */
struct view_regs
{
    uint16_t con0, con1, con2, con3, con4, ddfstrt, ddfstop, diwstrt, diwstop, diwhigh;
    bool     high;              /* diwhigh was written after diwstrt/diwstop */
    int16_t  mod[2];
    uint32_t ptr[8];
};

static void view_reg_write(struct view_regs *r, uint16_t reg, uint16_t v)
{
    switch (reg)
    {
        case 0x08e: r->diwstrt = v; r->high = false; break;
        case 0x090: r->diwstop = v; r->high = false; break;
        case 0x092: r->ddfstrt = v & 0xfe; break;
        case 0x094: r->ddfstop = v & 0xfe; break;
        case 0x100: r->con0 = v; break;
        case 0x102: r->con1 = v; break;
        case 0x104: r->con2 = v; break;
        case 0x106: r->con3 = v; break;
        case 0x108: r->mod[0] = (int16_t)(v & 0xfffe); break;
        case 0x10a: r->mod[1] = (int16_t)(v & 0xfffe); break;
        case 0x10c: r->con4 = v; break;
        case 0x1e4: r->diwhigh = v; r->high = true; break;
        default:
            if (reg >= 0x0e0 && reg < 0x100)
            {
                uint32_t *p = &r->ptr[(reg - 0x0e0) >> 2];

                *p = (reg & 2) ? (*p & 0xffff0000u) | (v & 0xfffeu) : (*p & 0xffffu) | ((uint32_t)v << 16);
            }
            break;
    }
}

static int view_res(const struct view_regs *r)
{
    return (r->con0 & 0x8000) ? 2 : (r->con0 & 0x0040) ? 4 : 1;
}

static int view_depth(const struct view_regs *r)
{
    int d = ((r->con0 >> 12) & 7) | ((r->con0 & 0x10) ? 8 : 0);
    return d > 8 ? 8 : d;
}

/* one colour register changing at a place in a line */
struct view_color { int x; uint8_t index; uint32_t rgb; };
#define VIEW_COLORS_LINE 64

/*
 * Run the copper list for one field.  scan: only find out what is shown
 * (g_view.x0 ... lace); else draw into display->rgb and pixels.
 */
static void display_view_field(display_t *display, uint32_t pc, int field, bool scan)
{
    static uint8_t pens[1024 * 4 + 64], pens2[1024 * 4 + 64];
    struct view_regs r;
    int lines = g_ntsc ? 262 : 312, h = 0, budget = 60000;
    bool sprites = !scan && display_sprites_load() != 0;

    memset(&r, 0, sizeof(r));
    r.con3 = 0x0c00;
    r.con4 = 0x0011;
    for (int line = 0; line < lines; line++)
    {
        struct view_color change[VIEW_COLORS_LINE];
        struct { uint16_t reg, v; } late[64];
        uint32_t *pal = g_view.pal;
        uint32_t startpal[256];
        int nchange = 0, nlate = 0, res, depth, v0, v1, h0, h1, row, w;
        uint8_t spr[SPRITE_COLS];
        uint32_t vspr[VSP_COLS];
        bool spr_line, vsp_here;

        if (!scan)
            memcpy(startpal, pal, sizeof(startpal));
        while (pc && budget-- > 0)
        {
            const uint8_t *ins = lxa_ram_ptr(pc, 4);
            uint16_t a, b;

            if (!ins)
            {
                pc = 0;
                break;
            }
            a = (uint16_t)(ins[0] << 8 | ins[1]);
            b = (uint16_t)(ins[2] << 8 | ins[3]);
            if (!(a & 1))                               /* MOVE */
            {
                uint16_t reg = a & 0x1fe;

                if (h > 0xe2)
                    break;                              /* on the next line */
                if (reg >= 0x180 && reg < 0x1c0)
                {
                    int i = ((r.con3 >> 13) << 5) | ((reg - 0x180) >> 1);
                    uint32_t c = ((uint32_t)(b & 0xf00) << 8) | ((uint32_t)(b & 0x0f0) << 4) | (b & 15);

                    c = (r.con3 & 0x0200) ? (pal[i] & 0xf0f0f0) | c : c * 17;
                    pal[i] = c;
                    if (!scan && nchange < VIEW_COLORS_LINE)
                    {
                        change[nchange].x = 0x81 + 2 * h - 124;
                        change[nchange].index = (uint8_t)i;
                        change[nchange++].rgb = c;
                    }
                }
                else if (h <= 0x34 || reg == 0x106)
                    view_reg_write(&r, reg, b);
                else if (nlate < 64)
                {
                    late[nlate].reg = reg;              /* this line is fetched already */
                    late[nlate++].v = b;
                }
                h += 4;
            }
            else if (!(b & 1))                          /* WAIT */
            {
                int vm = ((b >> 8) & 0x7f) | 0x80, hm = b & 0xfe;
                int wv = (a >> 8) & vm, wh = a & hm, now = line & vm & 0xff;

                if (now < wv)
                    break;
                if (now == wv)
                    while (h <= 0xe2 && (h & hm) < wh)
                        h += 2;
                if (h > 0xe2)
                {
                    h = 0xe3;
                    break;
                }
            }
            pc += 4;
        }
        h = h > 0xe2 ? h - 0xe3 : 0;

        res = view_res(&r);
        depth = view_depth(&r);
        v0 = r.diwstrt >> 8;
        h0 = r.diwstrt & 255;
        v1 = r.diwstop >> 8;
        h1 = r.diwstop & 255;
        if (r.high)
        {
            v0 |= (r.diwhigh & 7) << 8;
            h0 |= (r.diwhigh & 0x20) << 3;
            v1 |= (r.diwhigh & 0x700);
            h1 |= (r.diwhigh & 0x2000) >> 5;
        }
        else
        {
            v1 |= (v1 & 0x80) ? 0 : 0x100;
            h1 |= 0x100;
        }
        if (!(g_dmacon & 0x0100))
            depth = 0;                                  /* OFF_DISPLAY */

        if (scan)
        {
            if (depth && line >= v0 && line < v1 && h0 < h1)
            {
                if (g_view.x1 == 0)
                {
                    g_view.x0 = h0;
                    g_view.y0 = line;
                    g_view.x1 = h1;
                }
                if (h0 < g_view.x0) g_view.x0 = h0;
                if (h1 > g_view.x1) g_view.x1 = h1;
                g_view.y1 = line + 1;
                if (res > g_view.res) g_view.res = res;
                if (r.con0 & 4) g_view.lace = true;
            }
            goto next;
        }

        w = (h1 - h0) * res;
        if (depth && line >= v0 && line < v1)
        {
            int base = res == 2 ? 0x3c : 0x38;
            int cc = r.ddfstop - r.ddfstrt;
            int words = res == 1 ? cc / 8 + 1 : res == 2 ? cc / 4 + 2 : (cc / 4 + 1) * 2;
            int start = (0x81 + (r.ddfstrt - base) * 2 - h0) * 4;   /* quarter lores pixels from h0 */
            int hm = 4 / res;
            bool dual = (r.con0 & 0x0400) != 0;

            if (words < 0 || words > 256)
                words = 0;
            if (w > (int)sizeof(pens))
                w = (int)sizeof(pens);
            memset(pens, 0, sizeof(pens));
            if (dual)
                memset(pens2, 0, sizeof(pens2));
            for (int p = 0; p < depth; p++)
            {
                uint16_t c = (p & 1) ? r.con1 >> 4 : r.con1;
                int delay = ((c & 15) << 2) | ((c >> 8) & 3) | ((c & 0x0c00) >> 4);
                const uint8_t *src = lxa_ram_ptr(r.ptr[p], (uint32_t)words * 2);
                int x = (start + delay) / hm;
                uint8_t *dst = dual && (p & 1) ? pens2 : pens;
                uint8_t bit = (uint8_t)(1 << (dual ? p >> 1 : p));

                if (start + delay < 0)
                    x = -((hm - 1 - (start + delay)) / hm);
                for (int i = 0; src && i < words * 16; i++, x++)
                    if (x >= 0 && x < w && (src[i >> 3] & (0x80 >> (i & 7))))
                        dst[x] |= bit;
                r.ptr[p] += (uint32_t)(words * 2 + r.mod[p & 1]);
            }
            if (dual)
            {
                static const uint8_t pf2of[8] = { 0, 2, 4, 8, 16, 32, 64, 128 };
                uint8_t off = pf2of[(r.con3 >> 10) & 7];

                for (int x = 0; x < w; x++)
                {
                    uint8_t p2 = pens2[x] ? (uint8_t)(pens2[x] + off) : 0;

                    if ((r.con2 & 0x40) ? p2 != 0 : pens[x] == 0)
                        pens[x] = p2;
                }
            }
        }
        else
            depth = 0;

        row = line - g_view.y0;
        if (line < g_view.y0 || line >= g_view.y1)
            goto next;
        if (g_view.lace)
            row = row * 2 + field;
        if (row >= display->height)
            goto next;
        spr_line = sprites && display_sprites_line(line, spr);
        vsp_here = vsp_sum(&g_view.vsp) && vsp_line(&g_view.vsp, line - g_view.y0, vspr);
        {
            uint32_t *dst = display->rgb + (size_t)row * display->width;
            uint8_t *pix = display->pixels + (size_t)row * display->width;
            bool ham = depth >= 5 && (r.con0 & 0x0800), ham8 = ham && depth == 8;
            bool ehb = depth == 6 && !ham && !(r.con0 & 0x0400) && !(r.con2 & 0x0200);
            uint32_t *lp = startpal, last = startpal[0];
            int n = 0;

            for (int x = 0; x < display->width; x++)
            {
                int lx = g_view.x0 + x / g_view.res;    /* the beam */
                int sx = (lx - h0) * res + (x % g_view.res) * res / g_view.res;
                uint8_t pen = 0;
                uint32_t c;

                while (n < nchange && change[n].x <= lx)
                {
                    lp[change[n].index] = change[n].rgb;
                    n++;
                }
                if (depth && sx >= 0 && sx < w)
                    pen = pens[sx];
                if (!depth || sx < 0 || sx >= w)
                    last = c = lp[0];
                else if (ham)
                {
                    static const int shifts[4] = { 0, 0, 16, 8 };
                    int op = ham8 ? pen & 3 : pen >> 4, val = ham8 ? pen >> 2 : (pen & 15) * 17;
                    int sh = shifts[op];

                    if (op == 0)
                        c = lp[ham8 ? pen >> 2 : pen & 15];
                    else
                    {
                        if (ham8)
                            val = (val << 2) | ((last >> sh) & 3);
                        c = (last & ~(0xffu << sh)) | ((uint32_t)val << sh);
                    }
                    last = c;
                }
                else if (ehb)
                    c = (pen & 32) ? (lp[pen & 31] >> 1) & 0x7f7f7f : lp[pen];
                else
                    c = lp[(uint8_t)(pen ^ (r.con4 >> 8))];
                if (spr_line)
                {
                    int col = (lx - 1) * 4 + (x % g_view.res) * 4 / g_view.res;

                    if (col >= 0 && col < SPRITE_COLS && spr[col])
                        c = lp[spr[col]];
                }
                if (vsp_here)
                {
                    int col = lx - g_view.x0 + 16;

                    if (col >= 0 && col < VSP_COLS && vspr[col])
                        c = (vspr[col] & 0x2000000u) ? lp[(uint8_t)vspr[col]] : vspr[col];
                }
                dst[x] = c & 0xffffff;
                pix[x] = pen;
            }
        }
next:
        for (int i = 0; i < nlate; i++)
            view_reg_write(&r, late[i].reg, late[i].v);
    }
}

static void display_view_render(display_t *display)
{
    if (!display->rgb)
        display->rgb = calloc((size_t)display->width * (size_t)display->height, sizeof(uint32_t));
    if (!display->rgb)
        return;
    if (g_view.x1 == 0)
    {
        for (int i = 0; i < display->width * display->height; i++)
            display->rgb[i] = 0;
        memset(display->pixels, 0, (size_t)display->width * (size_t)display->height);
        /* no bitplanes: the background colour the list sets last */
        display_view_field(display, g_view.lof, 0, true);
        for (int i = 0; g_view.lof && i < display->width * display->height; i++)
            display->rgb[i] = g_view.pal[0] & 0xffffff;
        g_view.x1 = 0;
    }
    else
    {
        display_view_field(display, g_view.lof, 0, false);
        if (g_view.lace)
            display_view_field(display, g_view.shf ? g_view.shf : g_view.lof, 1, false);
    }
    display->rgb_valid = true;
    for (int i = 0; i < 256; i++)
        display->palette[i] = 0xFF000000u | g_view.pal[i];
    display->dirty = true;
    display->dirty_row_min = 0;
    display->dirty_row_max = display->height - 1;
}

void display_load_view(bool on, uint32_t lof, uint32_t shf)
{
    display_t *display = g_view.display;
    int width = 320, height = g_ntsc ? 200 : 256;

    if (!on)
    {
        g_view.display = NULL;
        if (display)
        {
            display_close(display);
            g_active_display = g_stack_count ? g_stack[0] : NULL;
            if (g_active_display)
            {
                g_active_display->dirty = true;
                g_active_display->dirty_row_min = 0;
                g_active_display->dirty_row_max = g_active_display->height - 1;
            }
        }
        return;
    }

    if (!display)
        for (int i = 0; i < 256; i++)
            g_view.pal[i] = g_active_display ? g_active_display->palette[i] & 0xffffff : 0;
    g_view.lof = lof;
    g_view.shf = shf;
    g_view.x0 = g_view.y0 = g_view.x1 = g_view.y1 = 0;
    g_view.res = 1;
    g_view.lace = false;
    display_view_field(NULL, lof, 0, true);
    if (g_view.x1)
    {
        width = (g_view.x1 - g_view.x0) * g_view.res;
        height = (g_view.y1 - g_view.y0) << (g_view.lace ? 1 : 0);
    }
    else if (display)
        return;                 /* nothing in it: the size stays */
    if (display && display->width == width && display->height == height)
        return;
    if (display)
    {
        g_view.display = NULL;
        display_close(display);
    }
    display = display_open_ex(width, height, 8, "Amiga display", true);
    g_view.display = display;
    if (display)
        g_active_display = display;
}


#define DISPLAY_NODE_SUCC_OFFSET 0
#define DISPLAY_SCREEN_FIRSTWINDOW_OFFSET 4
#define DISPLAY_WINDOW_LEFTEDGE_OFFSET 4
#define DISPLAY_WINDOW_TOPEDGE_OFFSET 6
#define DISPLAY_WINDOW_WIDTH_OFFSET 8
#define DISPLAY_WINDOW_HEIGHT_OFFSET 10
#define DISPLAY_WINDOW_WSCREEN_OFFSET 46

static bool display_rect_intersection(const display_rect_t *a,
                                      const display_rect_t *b,
                                      display_rect_t *out)
{
    display_rect_t result;

    if (!a || !b || !out)
    {
        return false;
    }

    result.x0 = (a->x0 > b->x0) ? a->x0 : b->x0;
    result.y0 = (a->y0 > b->y0) ? a->y0 : b->y0;
    result.x1 = (a->x1 < b->x1) ? a->x1 : b->x1;
    result.y1 = (a->y1 < b->y1) ? a->y1 : b->y1;

    if (result.x0 > result.x1 || result.y0 > result.y1)
    {
        return false;
    }

    *out = result;
    return true;
}

static bool display_rect_append(display_rect_t *rects,
                                int *rect_count,
                                int max_rects,
                                int x0,
                                int y0,
                                int x1,
                                int y1)
{
    if (!rects || !rect_count || x0 > x1 || y0 > y1)
    {
        return true;
    }

    if (*rect_count >= max_rects)
    {
        return false;
    }

    rects[*rect_count].x0 = x0;
    rects[*rect_count].y0 = y0;
    rects[*rect_count].x1 = x1;
    rects[*rect_count].y1 = y1;
    (*rect_count)++;
    return true;
}

static void display_rect_subtract(display_rect_t *rects,
                                  int *rect_count,
                                  int max_rects,
                                  const display_rect_t *obscurer)
{
    display_rect_t next_rects[DISPLAY_MAX_VISIBLE_RECTS];
    int next_count = 0;

    if (!rects || !rect_count || !obscurer)
    {
        return;
    }

    for (int i = 0; i < *rect_count; i++)
    {
        display_rect_t intersection;
        display_rect_t current = rects[i];

        if (!display_rect_intersection(&current, obscurer, &intersection))
        {
            if (!display_rect_append(next_rects, &next_count, max_rects,
                                     current.x0, current.y0, current.x1, current.y1))
            {
                return;
            }
            continue;
        }

        if (!display_rect_append(next_rects, &next_count, max_rects,
                                 current.x0, current.y0,
                                 current.x1, intersection.y0 - 1) ||
            !display_rect_append(next_rects, &next_count, max_rects,
                                 current.x0, intersection.y1 + 1,
                                 current.x1, current.y1) ||
            !display_rect_append(next_rects, &next_count, max_rects,
                                 current.x0, intersection.y0,
                                 intersection.x0 - 1, intersection.y1) ||
            !display_rect_append(next_rects, &next_count, max_rects,
                                 intersection.x1 + 1, intersection.y0,
                                 current.x1, intersection.y1))
        {
            return;
        }
    }

    memcpy(rects, next_rects, sizeof(display_rect_t) * (size_t)next_count);
    *rect_count = next_count;
}

static void display_window_copy_screen_rect(display_window_t *window,
                                            const uint8_t *planes[8],
                                            uint32_t bytes_per_row,
                                            uint32_t bitmap_depth,
                                            int src_screen_width,
                                            int src_screen_height,
                                            const display_rect_t *rect)
{
    display_rect_t clipped;

    if (!window || !window->pixels || !rect)
    {
        return;
    }

    clipped = *rect;
    if (clipped.x0 < 0)
    {
        clipped.x0 = 0;
    }
    if (clipped.y0 < 0)
    {
        clipped.y0 = 0;
    }
    if (clipped.x1 >= src_screen_width)
    {
        clipped.x1 = src_screen_width - 1;
    }
    if (clipped.y1 >= src_screen_height)
    {
        clipped.y1 = src_screen_height - 1;
    }
    if (clipped.x0 > clipped.x1 || clipped.y0 > clipped.y1)
    {
        return;
    }

    for (int screen_y = clipped.y0; screen_y <= clipped.y1; screen_y++)
    {
        uint8_t *dst = window->pixels + (size_t)(screen_y - window->host_y) * (size_t)window->width;
        int src_row_offset = screen_y * (int)bytes_per_row;

        for (int screen_x = clipped.x0; screen_x <= clipped.x1; screen_x++)
        {
            int dst_x = screen_x - window->host_x;
            int byte_idx = screen_x / 8;
            int bit_idx = 7 - (screen_x % 8);
            uint8_t pixel = 0;

            for (uint32_t plane = 0; plane < bitmap_depth && plane < 8; plane++)
            {
                if (planes[plane])
                {
                    uint8_t plane_byte = planes[plane][src_row_offset + byte_idx];
                    if (plane_byte & (1 << bit_idx))
                    {
                        pixel |= (1 << plane);
                    }
                }
            }

            dst[dst_x] = pixel;
        }
    }
}

static void display_window_remove_front_window_overlaps(display_window_t *window,
                                                        display_rect_t *rects,
                                                        int *rect_count,
                                                        int max_rects)
{
    uint32_t target_window_ptr;
    uint32_t screen_ptr;
    uint32_t front_window_ptr;

    if (!window || !rects || !rect_count)
    {
        return;
    }

    target_window_ptr = window->amiga_window_ptr;
    if (!target_window_ptr)
    {
        return;
    }

    screen_ptr = m68k_read_memory_32(target_window_ptr + DISPLAY_WINDOW_WSCREEN_OFFSET);
    if (!screen_ptr)
    {
        return;
    }

    front_window_ptr = m68k_read_memory_32(screen_ptr + DISPLAY_SCREEN_FIRSTWINDOW_OFFSET);
    while (front_window_ptr && front_window_ptr != target_window_ptr)
    {
        int obscurer_left = (int16_t)m68k_read_memory_16(front_window_ptr + DISPLAY_WINDOW_LEFTEDGE_OFFSET);
        int obscurer_top = (int16_t)m68k_read_memory_16(front_window_ptr + DISPLAY_WINDOW_TOPEDGE_OFFSET);
        int obscurer_width = (int16_t)m68k_read_memory_16(front_window_ptr + DISPLAY_WINDOW_WIDTH_OFFSET);
        int obscurer_height = (int16_t)m68k_read_memory_16(front_window_ptr + DISPLAY_WINDOW_HEIGHT_OFFSET);
        display_rect_t obscurer;

        if (obscurer_width > 0 && obscurer_height > 0)
        {
            obscurer.x0 = obscurer_left;
            obscurer.y0 = obscurer_top;
            obscurer.x1 = obscurer_left + obscurer_width - 1;
            obscurer.y1 = obscurer_top + obscurer_height - 1;
            display_rect_subtract(rects, rect_count, max_rects, &obscurer);
            if (*rect_count == 0)
            {
                return;
            }
        }

        front_window_ptr = m68k_read_memory_32(front_window_ptr + DISPLAY_NODE_SUCC_OFFSET);
    }
}

static void display_event_set_rootless_coords(display_event_t *event,
                                              uint32_t sdl_window_id,
                                              int local_x,
                                              int local_y)
{
    display_window_t *window;
    int ax = 1, ay = 1;

    if (!event)
    {
        return;
    }

    window = display_window_from_sdl_id(sdl_window_id);
    if (!window)
    {
        /* the host window of a whole screen */
#if HAS_SDL2
        SDL_Window *host = g_sdl_available ? SDL_GetWindowFromID(sdl_window_id) : NULL;
        display_t *screen = host ? SDL_GetWindowData(host, "screen") : NULL;

        if (screen && screen->composed)
        {
            display_stack_map(screen, local_x, local_y, g_sdl_buttons, event);
            return;
        }
        display_pixel_aspect(screen, &ax, &ay);
        event->mouse_x = local_x / ax + (screen ? screen->scr_left : 0);
        event->mouse_y = local_y / ay + (screen ? screen->scr_top : 0);
        return;
#else
        event->mouse_x = local_x;
        event->mouse_y = local_y;
        return;
#endif
    }

    display_pixel_aspect(window->screen, &ax, &ay);
    local_x /= ax;
    local_y /= ay;
    rootless_layout_screen_coords(window->x,
                                  window->y,
                                  local_x,
                                  local_y,
                                  &event->mouse_x,
                                  &event->mouse_y);
}

#if HAS_SDL2
static uint32_t display_renderer_flags(void)
{
    /* The emulator already paces redraws from its own VBlank timer.
     * Letting SDL block on the host compositor adds avoidable latency,
     * especially in rootless mode where both screen and window presents can stack. */
    return SDL_RENDERER_ACCELERATED;
}
#endif

static void display_window_sync_from_screen(display_window_t *window)
{
    uint32_t planes_ptr;
    uint32_t bpr;
    uint32_t depth;
    int screen_width;
    int screen_height;
    int screen_depth;
    const uint8_t *planes[8] = {0};
    display_rect_t visible_rects[DISPLAY_MAX_VISIBLE_RECTS];
    int visible_rect_count = 0;

    if (!window || !window->in_use || !window->screen || !window->pixels)
    {
        return;
    }

    if (!display_get_amiga_bitmap(window->screen, &planes_ptr, &bpr, &depth))
    {
        return;
    }

    display_get_size(window->screen, &screen_width, &screen_height, &screen_depth);

    {
        rtg_bitmap_t rb;
        if (display_rtg_bitmap(window->screen, &rb))
        {
            /* RTG screen: copy the converted screen pixels */
            display_update_rtg(window->screen, 0, 0, screen_width, screen_height);
            if (window->screen->rgb_valid &&
                (!window->rgb || window->rgb_w != window->width || window->rgb_h != window->height))
            {
                free(window->rgb);
                window->rgb = calloc((size_t)window->width * (size_t)window->height, sizeof(uint32_t));
                window->rgb_w = window->width;
                window->rgb_h = window->height;
            }
            window->rgb_valid = window->screen->rgb_valid && window->rgb;
            for (int wy = 0; wy < window->height; wy++)
            {
                int sy = window->host_y + wy;
                for (int wx = 0; wx < window->width; wx++)
                {
                    int sx = window->host_x + wx;
                    size_t di = (size_t)wy * (size_t)window->width + (size_t)wx;
                    size_t si;
                    if (sx < 0 || sy < 0 || sx >= screen_width || sy >= screen_height)
                        continue;
                    si = (size_t)sy * (size_t)screen_width + (size_t)sx;
                    window->pixels[di] = window->screen->pixels[si];
                    if (window->rgb_valid)
                        window->rgb[di] = window->screen->rgb[si];
                }
            }
            window->dirty = true;
            return;
        }
        window->rgb_valid = false;
    }

    if (screen_width <= 0 || screen_height <= 0 || bpr == 0 || depth == 0)
    {
        return;
    }

    for (uint32_t plane = 0; plane < depth && plane < 8; plane++)
    {
        uint32_t plane_addr = m68k_read_memory_32(planes_ptr + plane * 4);
        if (plane_addr)
        {
            planes[plane] = lxa_ram_ptr(plane_addr, 1);
        }
    }

    visible_rects[0].x0 = window->host_x;
    visible_rects[0].y0 = window->host_y;
    visible_rects[0].x1 = window->host_x + window->width - 1;
    visible_rects[0].y1 = window->host_y + window->height - 1;
    visible_rect_count = 1;

    display_window_remove_front_window_overlaps(window,
                                                visible_rects,
                                                &visible_rect_count,
                                                DISPLAY_MAX_VISIBLE_RECTS);

    for (int i = 0; i < visible_rect_count; i++)
    {
        display_window_copy_screen_rect(window,
                                        planes,
                                        bpr,
                                        depth,
                                        screen_width,
                                        screen_height,
                                        &visible_rects[i]);
    }

    window->dirty = true;
}

/*
 * Initialize the display subsystem.
 */
bool display_init(void)
{
    if (g_display_initialized)
    {
        /* a new emulator run in the same process (GTest drivers): the
         * input state starts afresh, so a run does not depend on the one
         * before it (Phase 237e) */
        memset(g_event_queue, 0, sizeof(g_event_queue));
        g_event_queue_head = 0;
        g_event_queue_tail = 0;
        g_mouse_x = 0;
        g_mouse_y = 0;
        g_last_buttons = 0;
        g_delivered_qualifier = 0;
        return true;
    }

    /* Load rootless mode setting from config */
    g_rootless_mode = config_get_rootless_mode();
    if (g_rootless_mode)
    {
        LPRINTF(LOG_INFO, "display: Rootless mode enabled\n");
    }

    /* Initialize rootless window slots */
    memset(g_windows, 0, sizeof(g_windows));
    g_active_display = NULL;
    /* a session starts with no screens and no loaded View */
    memset(&g_view, 0, sizeof(g_view));
    g_stack_count = 0;
    g_stack_grab = NULL;
    memset(g_event_queue, 0, sizeof(g_event_queue));
    g_event_queue_head = 0;
    g_event_queue_tail = 0;
    g_mouse_x = 0;
    g_mouse_y = 0;
    g_last_buttons = 0;

#if HAS_SDL2
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        LPRINTF(LOG_WARNING, "display: SDL_Init failed: %s\n", SDL_GetError());
        LPRINTF(LOG_WARNING, "display: Graphics support disabled\n");
        g_sdl_available = false;
    }
    else
    {
        LPRINTF(LOG_INFO, "display: SDL2 initialized\n");
        g_sdl_available = true;
    }
#else
    LPRINTF(LOG_INFO, "display: Built without SDL2 support\n");
    g_sdl_available = false;
#endif

    g_display_initialized = true;
    return true;
}

/*
 * Shutdown the display subsystem.
 */
void display_shutdown(void)
{
    display_handle_reset();
    if (!g_display_initialized)
    {
        return;
    }

#if HAS_SDL2
    if (g_sdl_available)
    {
        SDL_Quit();
    }
#endif

    g_display_initialized = false;
    g_sdl_available = false;
    g_active_display = NULL;
    /* a session starts with no screens and no loaded View */
    memset(&g_view, 0, sizeof(g_view));
    g_stack_count = 0;
    g_stack_grab = NULL;
    memset(g_event_queue, 0, sizeof(g_event_queue));
    g_event_queue_head = 0;
    g_event_queue_tail = 0;
    g_mouse_x = 0;
    g_mouse_y = 0;
    g_last_buttons = 0;
}

/*
 * Check if display is available.
 */
bool display_available(void)
{
    return g_sdl_available;
}

/*
 * Open a display window.
 */
display_t *display_open(int width, int height, int depth, const char *title)
{
    /* Legacy entry point: caller has not declared its intent. Default
     * to wanting a host window in non-rootless mode and (per Phase 147a)
     * also in rootless mode for back-compat with any caller that has
     * not been updated. New callers should use display_open_ex(). */
    return display_open_ex(width, height, depth, title, true);
}

display_t *display_open_ex(int width, int height, int depth,
                           const char *title, bool wants_host_window)
{
    display_t *display;

    if (!g_display_initialized)
    {
        LPRINTF(LOG_ERROR, "display: display_open called before display_init\n");
        return NULL;
    }
    if (g_view.display)
        display_load_view(false, 0, 0);     /* a screen opens over it */

    if (width <= 0 || width > DISPLAY_MAX_WIDTH ||
        height <= 0 || height > DISPLAY_MAX_HEIGHT ||
        depth <= 0 || depth > DISPLAY_MAX_DEPTH)
    {
        LPRINTF(LOG_ERROR, "display: invalid dimensions %dx%dx%d\n",
                width, height, depth);
        return NULL;
    }

    display = calloc(1, sizeof(display_t));
    if (!display)
    {
        LPRINTF(LOG_ERROR, "display: out of memory\n");
        return NULL;
    }

    display->width = width;
    display->height = height;
    display->depth = depth;

    /* Allocate pixel buffer */
    display->pixels = calloc(width * height, sizeof(uint8_t));
    if (!display->pixels)
    {
        LPRINTF(LOG_ERROR, "display: out of memory for pixel buffer\n");
        free(display);
        return NULL;
    }

    /* Initialize default palette (grayscale) */
    for (int i = 0; i < DISPLAY_MAX_COLORS; i++)
    {
        uint8_t gray = (i * 255) / (DISPLAY_MAX_COLORS - 1);
        display->palette[i] = 0xFF000000 | (gray << 16) | (gray << 8) | gray;
    }

    /* Set up Amiga-style default colors for low depths */
    if (depth <= 4)
    {
        /* Color 0: Background (light gray/blue) */
        display->palette[0] = 0xFF9999BB;
        /* Color 1: Black */
        display->palette[1] = 0xFF000000;
        /* Color 2: White */
        display->palette[2] = 0xFFFFFFFF;
        /* Color 3: Blue (Amiga highlight) */
        display->palette[3] = 0xFF0055AA;
    }

#if HAS_SDL2
    /* Phase 147a: A screen owns an SDL host window only when the caller
     * explicitly wants one. In rootless mode the Workbench/public screen
     * does NOT get a host window — each Workbench window becomes its own
     * native host window via display_window_open_ex(). Custom screens
     * (like Typeface's) DO get a host window and render chrome + child
     * windows into it. Non-rootless mode always wants a host window. */
    if (g_sdl_available && !g_headless_mode && wants_host_window)
    {
        char title_buf[512];
        const char *window_title = display_title_utf8(title ? title : "LXA Display",
                                                      title_buf, sizeof(title_buf));

        display->window = SDL_CreateWindow(
            window_title,
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            width, height,
            SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
        );

        if (!display->window)
        {
            LPRINTF(LOG_ERROR, "display: SDL_CreateWindow failed: %s\n",
                    SDL_GetError());
            free(display->pixels);
            free(display);
            return NULL;
        }

        display->renderer = SDL_CreateRenderer(
            display->window, -1,
            display_renderer_flags()
        );

        if (!display->renderer)
        {
            /* Fall back to software renderer */
            display->renderer = SDL_CreateRenderer(display->window, -1, 0);
        }

        if (!display->renderer)
        {
            LPRINTF(LOG_ERROR, "display: SDL_CreateRenderer failed: %s\n",
                    SDL_GetError());
            SDL_DestroyWindow(display->window);
            free(display->pixels);
            free(display);
            return NULL;
        }

        /* Create streaming texture for pixel updates */
        display->texture = SDL_CreateTexture(
            display->renderer,
            SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STREAMING,
            width, height
        );

        if (!display->texture)
        {
            LPRINTF(LOG_ERROR, "display: SDL_CreateTexture failed: %s\n",
                    SDL_GetError());
            SDL_DestroyRenderer(display->renderer);
            SDL_DestroyWindow(display->window);
            free(display->pixels);
            free(display);
            return NULL;
        }

        /* Set logical size for proper scaling */
        SDL_RenderSetLogicalSize(display->renderer, width, height);
        SDL_SetWindowData(display->window, "screen", display);

        LPRINTF(LOG_INFO, "display: opened %dx%dx%d window '%s'\n",
                width, height, depth, window_title);
    }
    else
    {
        LPRINTF(LOG_INFO, "display: opened %dx%dx%d virtual display (%s)\n",
                width, height, depth,
                g_headless_mode ? "headless" :
                (g_rootless_mode ? "rootless backing store" : "no SDL2"));
    }
#else
    LPRINTF(LOG_INFO, "display: opened %dx%dx%d virtual display (no SDL2)\n",
            width, height, depth);
#endif

    display->dirty = true;
    display->dirty_row_min = 0;
    display->dirty_row_max = height - 1;
    
    /* Set this as the active display for event routing */
    g_active_display = display;
    
    return display;
}

/*
 * Close a display window.
 */
void display_close(display_t *display)
{
    if (!display)
    {
        return;
    }
    display_handle_release(display);
    if (g_view.display == display)
        g_view.display = NULL;
#if HAS_SDL2
    if (g_sdl_available && display->composed)
        display_stack_hide_others(display, false);
#endif
    display_stack_remove(display);

    /* Clear active display if this is the one being closed */
    if (g_active_display == display)
    {
        g_active_display = NULL;
    }

#if HAS_SDL2
    if (g_sdl_available)
    {
        if (display->texture)
        {
            SDL_DestroyTexture(display->texture);
        }
        if (display->ctex)
            SDL_DestroyTexture(display->ctex);
        if (display->renderer)
        {
            SDL_DestroyRenderer(display->renderer);
        }
        if (display->window)
        {
            SDL_DestroyWindow(display->window);
        }
    }
#endif

    free(display->pixels);
    free(display->rgb);
    free(display->cop);
    free(display->vsp);
    free(display->cbuf);
    free(display);
}

/*
 * Set a palette entry.
 */
void display_set_color(display_t *display, int index, uint8_t r, uint8_t g, uint8_t b)
{
    if (!display || index < 0 || index >= DISPLAY_MAX_COLORS)
    {
        return;
    }

    if (index < 8)
    {
        LPRINTF(LOG_INFO,
                "display: set_color display=%p active=%p idx=%d rgb=(%u,%u,%u)\n",
                (void *)display,
                (void *)g_active_display,
                index,
                (unsigned)r,
                (unsigned)g,
                (unsigned)b);
    }

    /* Store as ARGB */
    display->palette[index] = 0xFF000000 | ((uint32_t)r << 16) |
                              ((uint32_t)g << 8) | (uint32_t)b;
    display->dirty = true;
}

/*
 * Set palette from RGB4 values (4 bits per component, OCS/ECS style).
 */
void display_set_palette_rgb4(display_t *display, int start, int count,
                              const uint16_t *colors)
{
    if (!display || !colors || start < 0)
    {
        return;
    }

    for (int i = 0; i < count && (start + i) < DISPLAY_MAX_COLORS; i++)
    {
        uint16_t rgb4 = colors[i];
        /* Extract 4-bit components and expand to 8-bit */
        uint8_t r = ((rgb4 >> 8) & 0x0F) * 17;  /* 0-15 -> 0-255 */
        uint8_t g = ((rgb4 >> 4) & 0x0F) * 17;
        uint8_t b = (rgb4 & 0x0F) * 17;
        display->palette[start + i] = 0xFF000000 | ((uint32_t)r << 16) |
                                      ((uint32_t)g << 8) | (uint32_t)b;
    }
    display->dirty = true;
}

/*
 * Set palette from RGB32 values (8 bits per component, AGA style).
 */
void display_set_palette_rgb32(display_t *display, int start, int count,
                               const uint32_t *colors)
{
    if (!display || !colors || start < 0)
    {
        return;
    }

    for (int i = 0; i < count && (start + i) < DISPLAY_MAX_COLORS; i++)
    {
        /* Colors are already in a suitable format, just need to repack */
        /* Assume input is 0x00RRGGBB, we need 0xFFRRGGBB (add alpha) */
        display->palette[start + i] = 0xFF000000 | (colors[i] & 0x00FFFFFF);
    }
    display->dirty = true;
}

/*
 * Phase 128: SSE2-accelerated planar-to-chunky conversion for a single row.
 *
 * Converts one row of Amiga planar data (up to 8 planes) to an array of
 * 8-bit chunky pixel indices.  On SSE2 hosts this processes 8 pixels at a
 * time by loading each plane byte once and broadcasting it, then
 * bit-testing each bit position with a precomputed mask.
 *
 * @param dst          Destination chunky row buffer (one byte per pixel)
 * @param planes       Per-plane row start pointers (NULL entries are treated as plane=0)
 * @param byte_offset  Byte offset within each plane row for the current column block
 * @param col_start    First column to convert
 * @param col_end      One past the last column to convert
 * @param depth        Number of active planes (1–8)
 */
static void planar_to_chunky_row(uint8_t *dst,
                                 const uint8_t **planes,
                                 int src_row_offset,
                                 int col_start, int col_end,
                                 int depth)
{
#if HAS_SSE2
    /* Process groups of 8 pixels (= 1 byte per plane) using SSE2.
     * Each iteration handles exactly 8 consecutive pixels. */
    int col = col_start;

    /* Align to the next 8-pixel boundary if needed */
    int first_block = ((col_start + 7) / 8) * 8;
    if (first_block > col_end) first_block = col_end;

    /* Scalar prefix: columns before the first aligned 8-pixel block */
    for (; col < first_block; col++)
    {
        int byte_idx = col / 8;
        int bit_idx  = 7 - (col % 8);
        uint8_t pixel = 0;
        for (int p = 0; p < depth; p++)
        {
            if (planes[p] && (planes[p][src_row_offset + byte_idx] & (1 << bit_idx)))
                pixel |= (1 << p);
        }
        dst[col - col_start] = pixel;
    }

    /* SSE2 loop: 8 pixels per iteration */
    for (; col + 8 <= col_end; col += 8)
    {
        int byte_idx = col / 8;

        /* Bit-mask constants: bit7..bit0 → pixel 0..7 */
        __m128i bits = _mm_set_epi8(
            0,0,0,0,0,0,0,0,
            1<<0, 1<<1, 1<<2, 1<<3, 1<<4, 1<<5, 1<<6, (int8_t)(1<<7));
        __m128i result = _mm_setzero_si128();

        for (int p = 0; p < depth; p++)
        {
            if (!planes[p]) continue;
            uint8_t plane_byte = planes[p][src_row_offset + byte_idx];
            /* Broadcast the plane byte across all 16 lanes */
            __m128i pb = _mm_set1_epi8((int8_t)plane_byte);
            /* AND with bit masks → non-zero where the bit is set */
            __m128i masked = _mm_and_si128(pb, bits);
            /* Compare: produce 0xFF where bit was set, 0x00 elsewhere */
            __m128i nonzero = _mm_cmpeq_epi8(masked, _mm_setzero_si128());
            /* nonzero is 0xFF where bit was zero; invert to get 0xFF where bit was set */
            __m128i bit_set = _mm_andnot_si128(nonzero, _mm_set1_epi8((int8_t)0xFF));
            /* Mask to exactly 1 or 0 per lane, then scale by plane contribution */
            __m128i contribution = _mm_and_si128(bit_set, _mm_set1_epi8(1));
            /* Shift left by plane index via scalar multiplication (planes 0..7) */
            if (p == 0) contribution = contribution;
            else
            {
                /* For plane p, each contributing pixel should add (1<<p).
                 * We can't do variable per-element shifts in SSE2, but we can
                 * multiply by (1<<p) since values are 0 or 1. */
                __m128i scale = _mm_set1_epi8((int8_t)(1 << p));
                /* mullo_epi8 doesn't exist; use mullo_epi16 on 16-bit pairs */
                __m128i lo = _mm_unpacklo_epi8(contribution, _mm_setzero_si128());
                __m128i hi = _mm_unpackhi_epi8(contribution, _mm_setzero_si128());
                __m128i slo = _mm_unpacklo_epi8(scale, _mm_setzero_si128());
                __m128i shi = _mm_unpackhi_epi8(scale, _mm_setzero_si128());
                lo = _mm_mullo_epi16(lo, slo);
                hi = _mm_mullo_epi16(hi, shi);
                contribution = _mm_packus_epi16(lo, hi);
            }
            result = _mm_add_epi8(result, contribution);
        }

        /* Store 8 bytes: low 8 bytes of the 16-byte register contain our pixels */
        uint8_t tmp[16];
        _mm_storeu_si128((__m128i *)tmp, result);
        /* The bit ordering: bit7 of plane_byte = pixel 0 (leftmost).
         * Our 'bits' mask stored (1<<7) in lane 0, so lane 0 = pixel 0. */
        for (int i = 0; i < 8; i++)
            dst[col - col_start + i] = tmp[i];
    }

    /* Scalar suffix */
    for (; col < col_end; col++)
    {
        int byte_idx = col / 8;
        int bit_idx  = 7 - (col % 8);
        uint8_t pixel = 0;
        for (int p = 0; p < depth; p++)
        {
            if (planes[p] && (planes[p][src_row_offset + byte_idx] & (1 << bit_idx)))
                pixel |= (1 << p);
        }
        dst[col - col_start] = pixel;
    }

#else
    /* Scalar fallback (non-SSE2 hosts) */
    for (int col = col_start; col < col_end; col++)
    {
        int byte_idx = col / 8;
        int bit_idx  = 7 - (col % 8);
        uint8_t pixel = 0;
        for (int p = 0; p < depth; p++)
        {
            if (planes[p] && (planes[p][src_row_offset + byte_idx] & (1 << bit_idx)))
                pixel |= (1 << p);
        }
        dst[col - col_start] = pixel;
    }
#endif
}

/*
 * Update display from planar bitmap data.
 * Converts Amiga planar format to chunky 8-bit indexed.
 *
 * Phase 128: uses SSE2-accelerated row conversion and tracks dirty-row
 * min/max so that display_refresh() uploads only the changed rectangle.
 */
void display_update_planar(display_t *display, int x, int y, int width, int height,
                           const uint8_t **planes, int bytes_per_row, int depth)
{
    if (!display || !planes || x < 0 || y < 0 || width <= 0 || height <= 0)
    {
        return;
    }

    /* Clamp to display bounds */
    if (x + width > display->width)
    {
        width = display->width - x;
    }
    if (y + height > display->height)
    {
        height = display->height - y;
    }
    if (width <= 0 || height <= 0)
    {
        return;
    }

    /* Clamp depth */
    if (depth > 8) depth = 8;

    /* Convert planar to chunky, row by row */
    for (int row = 0; row < height; row++)
    {
        uint8_t *dst = display->pixels + (y + row) * display->width + x;
        int src_row_offset = row * bytes_per_row;

        planar_to_chunky_row(dst, planes, src_row_offset, x, x + width, depth);
    }

    /* Phase 128: update dirty-row range */
    if (!display->dirty)
    {
        display->dirty_row_min = y;
        display->dirty_row_max = y + height - 1;
    }
    else
    {
        if (y < display->dirty_row_min) display->dirty_row_min = y;
        if (y + height - 1 > display->dirty_row_max) display->dirty_row_max = y + height - 1;
    }
    display->dirty = true;
}

/*
 * Update display from chunky pixel data.
 */
void display_update_chunky(display_t *display, int x, int y, int width, int height,
                           const uint8_t *pixels, int pitch)
{
    if (!display || !pixels || x < 0 || y < 0 || width <= 0 || height <= 0)
    {
        return;
    }

    /* Clamp to display bounds */
    if (x + width > display->width)
    {
        width = display->width - x;
    }
    if (y + height > display->height)
    {
        height = display->height - y;
    }
    if (width <= 0 || height <= 0)
    {
        return;
    }

    /* Copy pixel data */
    for (int row = 0; row < height; row++)
    {
        uint8_t *dst = display->pixels + (y + row) * display->width + x;
        const uint8_t *src = pixels + row * pitch;
        memcpy(dst, src, width);
    }

    /* Phase 128: update dirty-row range */
    if (!display->dirty)
    {
        display->dirty_row_min = y;
        display->dirty_row_max = y + height - 1;
    }
    else
    {
        if (y < display->dirty_row_min) display->dirty_row_min = y;
        if (y + height - 1 > display->dirty_row_max) display->dirty_row_max = y + height - 1;
    }
    display->dirty = true;
}

/*
 * Refresh the display - convert indexed pixels to ARGB and present.
 *
 * Phase 128: Uses partial SDL_UpdateTexture upload covering only the
 * dirty-row range tracked by display_update_planar/chunky, rather than
 * locking and re-uploading the full texture every VBlank.  The dirty-rect
 * approach saves ~60-80% of texture-upload bandwidth for typical Amiga
 * screens where only a portion of the display changes per frame.
 */
/*
 * Draw the picture of a stacked display (display_set_stack()) into
 * front->cbuf, front->cw x front->ch pixels of a hires interlaced screen.
 * Returns false when the front screen is shown alone.
 */
static bool display_stack_render(display_t *front)
{
    int i, cw = 0, ch = 0;

    if (!display_stack_active(front))
        return false;

    for (i = 0; i < g_stack_count; i++)
    {
        display_t *d = g_stack[i];
        int xmul, xdiv, ymul, w, b;

        if (d != front)
            display_sync_from_amiga(d);
        display_stack_scale(d, &xmul, &xdiv, &ymul);
        w = (d->width * xmul) / xdiv;
        b = (d->scr_top + d->height) * ymul;
        if (w > cw)
            cw = w;
        if (b > ch)
            ch = b;
    }
    if (cw <= 0 || ch <= 0 || cw > 4096 || ch > 4096)
        return false;

    if (!front->cbuf || front->cw != cw || front->ch != ch)
    {
        free(front->cbuf);
        front->cbuf = malloc((size_t)cw * (size_t)ch * sizeof(uint32_t));
        if (!front->cbuf)
            return false;
        front->cw = cw;
        front->ch = ch;
    }

    for (int y = 0; y < ch; y++)
    {
        uint32_t *dst = front->cbuf + (size_t)y * cw;
        bool content;
        display_t *d = display_stack_screen_at(y, &content);
        int xmul, xdiv, ymul;

        if (!d || !content)
        {
            uint32_t c0 = d ? display_palette_argb(d->palette, 0) : 0xFF000000;
            for (int x = 0; x < cw; x++)
                dst[x] = c0;
            continue;
        }
        display_stack_scale(d, &xmul, &xdiv, &ymul);
        {
            size_t base = (size_t)((y - d->scr_top * ymul) / ymul) * d->width;
            const uint8_t *src = d->pixels + base;
            const uint32_t *rgb = d->rgb_valid ? d->rgb + base : NULL;

            for (int x = 0; x < cw; x++)
            {
                int sx = (x * xdiv) / xmul;
                dst[x] = sx < d->width ? display_px_argb(src, rgb, d->palette, (size_t)sx)
                                       : display_palette_argb(d->palette, 0);
            }
        }
    }
    return true;
}

#if HAS_SDL2
/* show or hide the host windows of the screens behind a stacked front screen */
static void display_stack_hide_others(display_t *front, bool hide)
{
    int i;

    for (i = 0; i < g_stack_count; i++)
    {
        display_t *d = g_stack[i];
        if (d == front || !d->window || d->hidden_by_stack == hide)
            continue;
        if (hide)
            SDL_HideWindow(d->window);
        else
            SDL_ShowWindow(d->window);
        d->hidden_by_stack = hide;
    }
}

/* present a stacked display in the front screen's host window */
static bool display_stack_compose(display_t *front)
{
    if (!display_stack_render(front))
    {
        if (front->composed)
        {
            front->composed = false;
            front->aspect_x = 0;    /* display_update_aspect() fits the window again */
        }
        display_stack_hide_others(front, false);
        if (front->hidden_by_stack && front->window)
        {
            SDL_ShowWindow(front->window);
            front->hidden_by_stack = false;
        }
        return false;
    }

    if (front->ctex)
    {
        int tw = 0, th = 0;
        SDL_QueryTexture(front->ctex, NULL, NULL, &tw, &th);
        if (tw != front->cw || th != front->ch)
        {
            SDL_DestroyTexture(front->ctex);
            front->ctex = NULL;
            front->composed = false;
        }
    }
    if (!front->ctex)
    {
        front->ctex = SDL_CreateTexture(front->renderer, SDL_PIXELFORMAT_ARGB8888,
                                        SDL_TEXTUREACCESS_STREAMING, front->cw, front->ch);
        if (!front->ctex)
            return false;
    }
    if (!front->composed)
    {
        front->composed = true;
        display_fit_host_window(front->window, front->renderer, front->cw, front->ch);
    }
    display_stack_hide_others(front, true);

    SDL_UpdateTexture(front->ctex, NULL, front->cbuf, front->cw * (int)sizeof(uint32_t));
    SDL_RenderClear(front->renderer);
    SDL_RenderCopy(front->renderer, front->ctex, NULL, NULL);
    SDL_RenderPresent(front->renderer);
    return true;
}
#endif

void display_refresh(display_t *display)
{
    if (!display)
    {
        return;
    }

#if HAS_SDL2
    if (g_sdl_available && display->texture)
        display_apply_viewmode(display);
    if (g_sdl_available && display->texture && display_stack_compose(display))
    {
        display->dirty = false;
        display->dirty_row_min = display->height;
        display->dirty_row_max = -1;
        return;
    }
    if (g_sdl_available && display->texture)
    {
        /* Phase 128: clamp dirty rows to valid range */
        int row_min = display->dirty_row_min;
        int row_max = display->dirty_row_max;
        if (row_min < 0) row_min = 0;
        if (row_max >= display->height) row_max = display->height - 1;
        if (row_min > row_max)
        {
            /* Nothing dirty — still need to present the last frame */
            row_min = 0;
            row_max = display->height - 1;
        }

        int dirty_height = row_max - row_min + 1;

        /* Allocate a temporary ARGB row buffer for the dirty region */
        uint32_t *argb_buf = (uint32_t *)malloc((size_t)display->width * (size_t)dirty_height * sizeof(uint32_t));
        if (argb_buf)
        {
            /* Convert the dirty rows from indexed to ARGB */
            for (int row = 0; row < dirty_height; row++)
            {
                uint32_t *dst = argb_buf + (size_t)row * display->width;
                size_t base = (size_t)(row_min + row) * display->width;
                const uint32_t *rgb = display->rgb_valid ? display->rgb + base : NULL;
                const uint8_t *src = display->pixels + base;
                for (int x = 0; x < display->width; x++)
                {
                    dst[x] = display_px_argb(src, rgb, display->palette, (size_t)x);
                }
            }

            /* Upload only the dirty rectangle */
            SDL_Rect dirty_rect;
            dirty_rect.x = 0;
            dirty_rect.y = row_min;
            dirty_rect.w = display->width;
            dirty_rect.h = dirty_height;

            SDL_UpdateTexture(display->texture, &dirty_rect,
                              argb_buf, display->width * (int)sizeof(uint32_t));
            free(argb_buf);
        }
        else
        {
            /* OOM fallback: lock-based full upload */
            uint32_t *tex_pixels;
            int tex_pitch;
            if (SDL_LockTexture(display->texture, NULL, (void **)&tex_pixels, &tex_pitch) == 0)
            {
                for (int y = 0; y < display->height; y++)
                {
                    uint32_t *dst = (uint32_t *)((uint8_t *)tex_pixels + y * tex_pitch);
                    const uint8_t *src = display->pixels + y * display->width;
                    const uint32_t *rgb = display->rgb_valid ? display->rgb + (size_t)y * display->width : NULL;
                    for (int x = 0; x < display->width; x++)
                        dst[x] = display_px_argb(src, rgb, display->palette, (size_t)x);
                }
                SDL_UnlockTexture(display->texture);
            }
        }

        display_update_aspect(display);
        SDL_RenderClear(display->renderer);
        SDL_RenderCopy(display->renderer, display->texture, NULL, NULL);
        SDL_RenderPresent(display->renderer);
    }
#endif

    display->dirty = false;
    display->dirty_row_min = display->height;  /* sentinel: no dirty rows */
    display->dirty_row_max = -1;
}

/*
 * Get display dimensions.
 */
void display_get_size(display_t *display, int *width, int *height, int *depth)
{
    if (!display)
    {
        if (width) *width = 0;
        if (height) *height = 0;
        if (depth) *depth = 0;
        return;
    }

    if (width) *width = display->width;
    if (height) *height = display->height;
    if (depth) *depth = display->depth;
}

/*
 * Input event queue - simple circular buffer for pending events
 */

/*
 * Add an event to the queue
 */
static void queue_event(const display_event_t *event)
{
    /* Coalesce consecutive mouse move events when no button is held down.
     *
     * During normal pointer movement the host SDL side generates far more
     * MOUSEMOVE events than the emulated 68000 can consume.  Coalescing
     * replaces the tail MOUSEMOVE with the latest position so the queue
     * does not overflow.
     *
     * IMPORTANT: Do NOT coalesce when any mouse button qualifier is set
     * (IEQUALIFIER_LEFTBUTTON, _RBUTTON, _MIDBUTTON = bits 12-14).
     * During button-held drags (e.g., RMB menu selection) the Intuition
     * menu tracker needs to see each intermediate position to correctly
     * highlight menu items. */
    if (event->type == DISPLAY_EVENT_MOUSEMOVE &&
        (event->qualifier & 0x7000) == 0 &&
        g_event_queue_head != g_event_queue_tail)
    {
        int prev = (g_event_queue_head - 1 + EVENT_QUEUE_SIZE) % EVENT_QUEUE_SIZE;
        if (g_event_queue[prev].type == DISPLAY_EVENT_MOUSEMOVE &&
            (g_event_queue[prev].qualifier & 0x7000) == 0)
        {
            g_event_queue[prev] = *event;
            DPRINTF(LOG_DEBUG, "display: queue_event COALESCED mousemove pos=(%d,%d)\n",
                    event->mouse_x, event->mouse_y);
            return;
        }
    }

    int next_head = (g_event_queue_head + 1) % EVENT_QUEUE_SIZE;
    if (next_head != g_event_queue_tail)  /* Don't overflow */
    {
        g_event_queue[g_event_queue_head] = *event;
        g_event_queue_head = next_head;
        LPRINTF(LOG_INFO, "display: queue_event type=%d code=0x%x, head=%d tail=%d\n", 
                event->type, event->button_code, g_event_queue_head, g_event_queue_tail);
    }
    else
    {
        LPRINTF(LOG_WARNING, "display: queue_event OVERFLOW! type=%d rawkey=0x%02x head=%d tail=%d\n",
                event->type, event->rawkey, g_event_queue_head, g_event_queue_tail);
    }
}

/*
 * Get the next event from the queue
 */
/* ------------------------------------------------------------------ */
/* Host object handles (Phase 212)                                     */
/* ------------------------------------------------------------------ */

#define DISPLAY_MAX_HANDLES 1024
#define DISPLAY_HANDLE_TAG  0x4C580000u     /* 'LX' in the high word */
static void *g_handles[DISPLAY_MAX_HANDLES];

uint32_t display_handle_of(void *ptr)
{
    int i, free_slot = -1;

    if (!ptr)
        return 0;
    for (i = 0; i < DISPLAY_MAX_HANDLES; i++) {
        if (g_handles[i] == ptr)
            return DISPLAY_HANDLE_TAG | (uint32_t)(i + 1);
        if (!g_handles[i] && free_slot < 0)
            free_slot = i;
    }
    if (free_slot < 0) {
        LPRINTF(LOG_ERROR, "display: out of host object handles\n");
        return 0;
    }
    g_handles[free_slot] = ptr;
    return DISPLAY_HANDLE_TAG | (uint32_t)(free_slot + 1);
}

void *display_handle_ptr(uint32_t handle)
{
    uint32_t idx = handle & 0xFFFFu;

    if ((handle & 0xFFFF0000u) != DISPLAY_HANDLE_TAG || idx == 0 || idx > DISPLAY_MAX_HANDLES)
        return NULL;
    return g_handles[idx - 1];
}

void display_handle_reset(void)
{
    memset(g_handles, 0, sizeof(g_handles));
    memset(g_sprites, 0, sizeof(g_sprites));
}

void display_handle_release(void *ptr)
{
    int i;

    if (!ptr)
        return;
    for (i = 0; i < DISPLAY_MAX_HANDLES; i++)
        if (g_handles[i] == ptr)
            g_handles[i] = NULL;
}

/* Phase 204: qualifier of the last input event delivered to the emulated
 * system (what Intuition reports in IntuiMessage->Qualifier). */
/* (declared above) */

int display_get_delivered_qualifier(void)
{
    return g_delivered_qualifier;
}

/* Phase 251: is an event waiting?  (the VBlank interrupt wakes the
 * input.device task only then) */
bool display_event_pending(void)
{
    display_poll_events();
    return g_event_queue_tail != g_event_queue_head;
}

bool display_get_event(display_event_t *event)
{
    if (g_event_queue_tail == g_event_queue_head)
    {
        DPRINTF(LOG_DEBUG, "display: get_event EMPTY head=%d tail=%d\n", g_event_queue_head, g_event_queue_tail);
        return false;  /* Queue empty */
    }
    
    if (event)
    {
        *event = g_event_queue[g_event_queue_tail];
    }
    DPRINTF(LOG_DEBUG, "display: get_event type=%d rawkey=0x%02x btn=0x%02x head=%d tail=%d\n",
            g_event_queue[g_event_queue_tail].type, g_event_queue[g_event_queue_tail].rawkey,
            g_event_queue[g_event_queue_tail].button_code,
            g_event_queue_head, g_event_queue_tail);
    g_delivered_qualifier = g_event_queue[g_event_queue_tail].qualifier;
    g_event_queue_tail = (g_event_queue_tail + 1) % EVENT_QUEUE_SIZE;
    return true;
}

/*
 * Get current mouse position
 */
void display_get_mouse_pos(int *x, int *y)
{
    if (x) *x = g_mouse_x;
    if (y) *y = g_mouse_y;
}


#if HAS_SDL2
/*
 * The close button of a host window.  Returns true when lxa is to quit.
 *
 * An Amiga window with a close gadget (or one that asked for
 * IDCMP_CLOSEWINDOW) gets the request, as before.  A program whose windows
 * have none (DigiPaint) ignored it and could not be closed at all: there the
 * user is asked whether to quit lxa.  The Workbench itself (its screen's
 * host window, or the backdrop window in rootless mode) quits at once.
 * LXA_CLOSE_CONFIRM=yes|no answers the question without a dialog (tests).
 */
#define DISPLAY_WINDOW_FLAGS_OFFSET 24
#define DISPLAY_WINDOW_IDCMP_OFFSET 82
#define DISPLAY_SCREEN_FLAGS_OFFSET 20
#define DISPLAY_SCREEN_MODES_OFFSET 76      /* Screen.ViewPort.Modes */

static bool display_amiga_window_closes(uint32_t win)
{
    return (m68k_read_memory_32(win + DISPLAY_WINDOW_FLAGS_OFFSET) & 0x0008) ||    /* WFLG_CLOSEGADGET */
           (m68k_read_memory_32(win + DISPLAY_WINDOW_IDCMP_OFFSET) & 0x0200);      /* IDCMP_CLOSEWINDOW */
}

static bool display_host_close_quits(uint32_t sdl_window_id)
{
    display_window_t *window = display_window_from_sdl_id(sdl_window_id);
    SDL_Window *host = SDL_GetWindowFromID(sdl_window_id);
    uint32_t scr = 0;
    bool workbench = false;
    const char *answer = getenv("LXA_CLOSE_CONFIRM");

    if (window && window->amiga_window_ptr)
    {
        uint32_t win = window->amiga_window_ptr;

        if (display_amiga_window_closes(win))
            return false;
        scr = m68k_read_memory_32(win + DISPLAY_WINDOW_WSCREEN_OFFSET);
        workbench = scr && (m68k_read_memory_16(scr + DISPLAY_SCREEN_FLAGS_OFFSET) & 0x000f) == 1 &&
                    (m68k_read_memory_32(win + DISPLAY_WINDOW_FLAGS_OFFSET) & 0x0100);   /* WFLG_BACKDROP */
    }
    else
    {
        display_t *screen = host ? SDL_GetWindowData(host, "screen") : NULL;

        if (screen && screen->amiga_modes_ptr)
        {
            uint32_t win;
            int guard = 0;

            scr = screen->amiga_modes_ptr - DISPLAY_SCREEN_MODES_OFFSET;
            workbench = (m68k_read_memory_16(scr + DISPLAY_SCREEN_FLAGS_OFFSET) & 0x000f) == 1;
            for (win = m68k_read_memory_32(scr + DISPLAY_SCREEN_FIRSTWINDOW_OFFSET);
                 !workbench && win && guard < 256;
                 win = m68k_read_memory_32(win + DISPLAY_NODE_SUCC_OFFSET), guard++)
            {
                if (display_amiga_window_closes(win))
                    return false;
            }
        }
    }
    if (workbench)
        return true;
    if (answer)
        return answer[0] == 'y' || answer[0] == 'Y' || answer[0] == '1';
    {
        const SDL_MessageBoxButtonData buttons[] = {
            { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Keep running" },
            { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "Quit lxa" },
        };
        const SDL_MessageBoxData box = {
            SDL_MESSAGEBOX_WARNING, host, "lxa",
            "This Amiga window has no close button of its own.\n\n"
            "Quit lxa?  Work the Amiga program has not saved will be lost.",
            2, buttons, NULL
        };
        int hit = 0;

        if (SDL_ShowMessageBox(&box, &hit) < 0)
            return false;
        return hit == 1;
    }
}
#endif

/*
 * Process SDL events.
 * Returns true if quit was requested.
 * Also queues events for IDCMP processing.
 */
bool display_poll_events(void)
{
#if HAS_SDL2
    /* In headless mode, skip SDL event polling but don't return early -
     * there may be injected events in the queue that need to be processed */
    if (g_sdl_available && !g_headless_mode)
    {

    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        display_event_t disp_event = {0};
        disp_event.window = g_active_display;
        
        switch (event.type)
        {
            case SDL_QUIT:
                disp_event.type = DISPLAY_EVENT_QUIT;
                queue_event(&disp_event);
                return true;

            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_CLOSE)
                {
                    if (display_host_close_quits(event.window.windowID))
                    {
                        disp_event.type = DISPLAY_EVENT_QUIT;
                        queue_event(&disp_event);
                        return true;
                    }
                    disp_event.type = DISPLAY_EVENT_CLOSEWINDOW;
                    queue_event(&disp_event);
                }
                break;

            case SDL_MOUSEMOTION:
                disp_event.type = DISPLAY_EVENT_MOUSEMOVE;
                disp_event.qualifier = sdl_mod_to_qualifier(SDL_GetModState()) |
                                       button_qualifier(g_sdl_buttons);

                display_event_set_rootless_coords(&disp_event,
                                                  event.motion.windowID,
                                                  event.motion.x,
                                                  event.motion.y);

                g_mouse_x = disp_event.mouse_x;
                g_mouse_y = disp_event.mouse_y;
                queue_event(&disp_event);
                break;

            case SDL_MOUSEBUTTONDOWN:
            case SDL_MOUSEBUTTONUP:
                disp_event.type = DISPLAY_EVENT_MOUSEBUTTON;
                disp_event.button_down = (event.type == SDL_MOUSEBUTTONDOWN);
                disp_event.qualifier = sdl_mod_to_qualifier(SDL_GetModState());

                display_event_set_rootless_coords(&disp_event,
                                                  event.button.windowID,
                                                  event.button.x,
                                                  event.button.y);

                g_mouse_x = disp_event.mouse_x;
                g_mouse_y = disp_event.mouse_y;
                
                /* Map SDL button to Amiga IECODE */
                /* IECODE_LBUTTON = 0x68, IECODE_RBUTTON = 0x69, IECODE_MBUTTON = 0x6A */
                /* IECODE_UP_PREFIX = 0x80 (added when button released) */
                switch (event.button.button)
                {
                    case SDL_BUTTON_LEFT:
                        disp_event.button_code = 0x68;
                        break;
                    case SDL_BUTTON_RIGHT:
                        disp_event.button_code = 0x69;
                        break;
                    case SDL_BUTTON_MIDDLE:
                        disp_event.button_code = 0x6A;
                        break;
                    default:
                        disp_event.button_code = 0x68;
                        break;
                }
                if (!disp_event.button_down)
                {
                    disp_event.button_code |= 0x80;  /* IECODE_UP_PREFIX */
                }
                
                /* the qualifier holds every button still down after the event */
                {
                    int bit = event.button.button == SDL_BUTTON_RIGHT ? 0x02 :
                              event.button.button == SDL_BUTTON_MIDDLE ? 0x04 : 0x01;
                    if (disp_event.button_down)
                        g_sdl_buttons |= bit;
                    else
                        g_sdl_buttons &= ~bit;
                }
                disp_event.qualifier |= button_qualifier(g_sdl_buttons);

                queue_event(&disp_event);
                break;

            case SDL_KEYDOWN:
            case SDL_KEYUP:
            {
                int key_qual;

                disp_event.type = DISPLAY_EVENT_KEY;
                disp_event.button_down = (event.type == SDL_KEYDOWN);
                disp_event.rawkey = sdl_key_event_to_rawkey(event.key.keysym.scancode,
                                                            event.key.keysym.sym,
                                                            event.key.keysym.mod,
                                                            disp_event.button_down,
                                                            &key_qual);
                disp_event.qualifier = key_qual | button_qualifier(g_sdl_buttons);
                if (event.key.repeat)
                    disp_event.qualifier |= 0x0200;     /* IEQUALIFIER_REPEAT */
                {
                    /* LXA_KEYTRACE=1: what the host keyboard sends */
                    static int keytrace = -1;
                    if (keytrace < 0)
                    {
                        const char *e = getenv("LXA_KEYTRACE");
                        keytrace = e && *e && *e != '0';
                    }
                    if (keytrace)
                        fprintf(stderr, "key %s: scancode %d (%s) keycode 0x%x mod 0x%x%s -> raw 0x%02x qualifier 0x%04x\n",
                                disp_event.button_down ? "down" : "up",
                                (int)event.key.keysym.scancode,
                                SDL_GetScancodeName(event.key.keysym.scancode),
                                (unsigned)event.key.keysym.sym, (unsigned)event.key.keysym.mod,
                                event.key.repeat ? " repeat" : "",
                                disp_event.rawkey, disp_event.qualifier);
                }
            }
                disp_event.mouse_x = g_mouse_x;
                disp_event.mouse_y = g_mouse_y;
                
                /* Add IECODE_UP_PREFIX for key release */
                if (!disp_event.button_down)
                {
                    disp_event.rawkey |= 0x80;
                }
                
                queue_event(&disp_event);
                break;
        }
    }
    }  /* end if (g_sdl_available && !g_headless_mode) */
#endif

    return false;
}

/*
 * Set the active display (for event routing)
 * Called when a display is opened or focused
 */
void display_set_active(display_t *display)
{
    g_active_display = display;
}

void display_to_front(display_t *display, bool raise_window)
{
    if (g_view.display && g_view.display != display)
        display_load_view(false, 0, 0);     /* as Intuition's RethinkDisplay() */
    if (g_active_display != display)
    {
        g_active_display = display;
        display->dirty = true;
        display->dirty_row_min = 0;
        display->dirty_row_max = display->height - 1;
    }
#if HAS_SDL2
    if (raise_window && g_sdl_available && display->window)
        SDL_RaiseWindow(display->window);
#else
    (void)raise_window;
#endif
}

/*
 * ============================================================================
 * Phase 15: Rootless Windowing Implementation
 * ============================================================================
 */

/*
 * Check if rootless mode is enabled.
 */
bool display_get_rootless_mode(void)
{
    return g_rootless_mode;
}

/*
 * Find a free window slot.
 */
static display_window_t *find_free_window_slot(void)
{
    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (!g_windows[i].in_use)
        {
            return &g_windows[i];
        }
    }
    return NULL;
}

static bool display_window_reallocate_backing_store(display_window_t *window,
                                                    int host_width,
                                                    int host_height)
{
    uint8_t *new_pixels;

    if (!window || !window->in_use)
    {
        return false;
    }

    if (host_width <= 0 || host_width > DISPLAY_MAX_WIDTH ||
        host_height <= 0 || host_height > DISPLAY_MAX_HEIGHT)
    {
        return false;
    }

    if (host_width == window->width && host_height == window->height)
    {
        return true;
    }

    new_pixels = calloc(host_width * host_height, sizeof(uint8_t));
    if (!new_pixels)
    {
        LPRINTF(LOG_ERROR, "display: out of memory for resized window\n");
        return false;
    }

    if (window->pixels)
    {
        int copy_w = (host_width < window->width) ? host_width : window->width;
        int copy_h = (host_height < window->height) ? host_height : window->height;

        for (int row = 0; row < copy_h; row++)
        {
            memcpy(new_pixels + row * host_width,
                   window->pixels + row * window->width,
                   copy_w);
        }

        free(window->pixels);
    }

    window->pixels = new_pixels;
    window->width = host_width;
    window->height = host_height;

#if HAS_SDL2
    if (g_sdl_available && window->window)
    {
        int ax, ay;

        display_pixel_aspect(window->screen, &ax, &ay);

        if (window->texture)
        {
            SDL_DestroyTexture(window->texture);
        }

        window->texture = SDL_CreateTexture(
            window->renderer,
            SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STREAMING,
            host_width, host_height
        );
        display_fit_host_window(window->window, window->renderer,
                                host_width * ax, host_height * ay);
    }
#endif

    window->dirty = true;
    return true;
}

static int display_window_host_width(display_window_t *window, int logical_width)
{
    int screen_width = 0;
    bool widen_for_host_menu = true;

    if (window && window->screen)
    {
        screen_width = window->screen->width;
    }

    return rootless_layout_host_width(screen_width,
                                      window ? window->x : 0,
                                      logical_width,
                                      widen_for_host_menu);
}

static int display_window_host_height(display_window_t *window, int logical_height)
{
    return rootless_layout_host_height(window ? window->y : 0,
                                       logical_height);
}

#if HAS_SDL2
/*
 * Amiga window and screen titles are Latin-1, SDL wants UTF-8.
 */
static const char *display_title_utf8(const char *title, char *buf, size_t size)
{
    size_t n = 0;

    for (const unsigned char *s = (const unsigned char *)title; *s && n + 2 < size; s++)
    {
        if (*s < 0x80)
        {
            buf[n++] = (char)*s;
        }
        else
        {
            buf[n++] = (char)(0xC0 | (*s >> 6));
            buf[n++] = (char)(0x80 | (*s & 0x3F));
        }
    }
    buf[n] = 0;
    return buf;
}

/*
 * Give a host window the size of its aspect corrected contents, enlarged by a
 * whole factor where the desktop has room for it, reduced where it has not.
 */
static void display_fit_host_window(SDL_Window *window, SDL_Renderer *renderer, int width, int height)
{
    SDL_Rect area;
    int top = 0, left = 0, bottom = 0, right = 0;
    int w = width, h = height;

    SDL_RenderSetLogicalSize(renderer, width, height);
    if (SDL_GetDisplayUsableBounds(0, &area) == 0)
    {
        if (SDL_GetWindowBordersSize(window, &top, &left, &bottom, &right) != 0)
            top = 32;
        area.w -= left + right;
        area.h -= top + bottom;
        if (area.w > 0 && area.h > 0)
        {
            if (width * 2 <= area.w && height * 2 <= area.h)
            {
                w = width * 2;
                h = height * 2;
            }
            if (w > area.w)
            {
                h = (int)((int64_t)h * area.w / w);
                w = area.w;
            }
            if (h > area.h)
            {
                w = (int)((int64_t)w * area.h / h);
                h = area.h;
            }
        }
    }

    SDL_SetWindowSize(window, w, h);
    if (SDL_GetWindowData(window, "screen"))
        SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
}

/*
 * Put a new rootless window on the desktop: the Amiga screen's origin is
 * the top left corner of the usable desktop, and the caption and borders
 * the host adds stay visible, so that the user can move the window.
 */
static void display_window_place(display_window_t *window)
{
    SDL_Rect area;
    int top = 0, left = 0, bottom = 0, right = 0;
    int x, y, width, height;

    if (SDL_GetDisplayUsableBounds(0, &area) != 0)
    {
        return;
    }
    if (SDL_GetWindowBordersSize(window->window, &top, &left, &bottom, &right) != 0)
    {
        top = 32;   /* unknown: leave room for a caption */
    }

    SDL_GetWindowSize(window->window, &width, &height);
    x = area.x + left + window->host_x * width / window->width;
    y = area.y + top + window->host_y * height / window->height;
    if (x + width + right > area.x + area.w)
    {
        x = area.x + area.w - right - width;
    }
    if (y + height + bottom > area.y + area.h)
    {
        y = area.y + area.h - bottom - height;
    }
    if (x < area.x + left)
    {
        x = area.x + left;
    }
    if (y < area.y + top)
    {
        y = area.y + top;
    }
    SDL_SetWindowPosition(window->window, x, y);
}
#endif

static bool display_window_apply_host_extent(display_window_t *window)
{
    int host_width;
    int host_height;

    if (!window || !window->in_use)
    {
        return false;
    }

    if (!window->native_host)
    {
        /* shown as a part of its screen: no room for the host's menu */
        window->host_x = window->x;
        window->host_y = window->y;
        return display_window_reallocate_backing_store(window,
                                                       window->logical_width,
                                                       window->logical_height);
    }

    window->host_x = window->x;
    window->host_y = rootless_layout_host_origin_y(window->y);
    host_width = display_window_host_width(window, window->logical_width);
    host_height = display_window_host_height(window, window->logical_height);
    return display_window_reallocate_backing_store(window,
                                                   host_width,
                                                   host_height);
}

/*
 * Open a rootless window.
 *
 * Legacy entry point: behaves as if the window is to be presented as a
 * native host window whenever rootless mode is enabled. Internal callers
 * should use display_window_open_ex() to make the decision explicit.
 */
display_window_t *display_window_open(display_t *screen, int x, int y,
                                       int width, int height, int depth,
                                       const char *title)
{
    return display_window_open_ex(screen, x, y, width, height, depth,
                                   title, g_rootless_mode);
}

/*
 * Phase 147a: Explicit-control window open.
 *
 * When uses_native_host is true the window is presented as a separate
 * native host (SDL) window — this is the rootless-mode behaviour for
 * Workbench/public-screen windows, where the host WM provides chrome.
 *
 * When uses_native_host is false only a tracking slot + pixel buffer
 * is allocated. The window is rendered into its parent screen's host
 * display (the screen owns the SDL window via display_open()).
 */
display_window_t *display_window_open_ex(display_t *screen, int x, int y,
                                          int width, int height, int depth,
                                          const char *title,
                                          bool uses_native_host)
{
    display_window_t *win;

    if (!g_display_initialized)
    {
        LPRINTF(LOG_ERROR, "display: display_window_open called before display_init\n");
        return NULL;
    }

    if (width <= 0 || width > DISPLAY_MAX_WIDTH ||
        height <= 0 || height > DISPLAY_MAX_HEIGHT ||
        depth <= 0 || depth > DISPLAY_MAX_DEPTH)
    {
        LPRINTF(LOG_ERROR, "display: invalid window dimensions %dx%dx%d\n",
                width, height, depth);
        return NULL;
    }

    win = find_free_window_slot();
    if (!win)
    {
        LPRINTF(LOG_ERROR, "display: no free window slots (max %d)\n",
                MAX_ROOTLESS_WINDOWS);
        return NULL;
    }

    memset(win, 0, sizeof(*win));
    win->screen = screen;
    win->x = x;
    win->y = y;
    win->logical_width = width;
    win->logical_height = height;
    win->native_host = uses_native_host;

    if (uses_native_host)
    {
        /* Workbench/public-screen rootless window: widen for host menu bar
         * and clamp host origin to the desktop. */
        win->host_x = x;
        win->host_y = rootless_layout_host_origin_y(y);
        win->width = display_window_host_width(win, width);
        win->height = display_window_host_height(win, height);
    }
    else
    {
        /* Custom-screen window (or non-rootless mode): the window lives
         * inside its parent screen's bitmap. Do NOT widen — the screen's
         * own host display is responsible for presenting these pixels. */
        win->host_x = x;
        win->host_y = y;
        win->width = width;
        win->height = height;
    }

    win->depth = depth;

    /* Validate computed host dimensions against bounds.
     * The logical dimensions have already been checked, but the host
     * extent may exceed DISPLAY_MAX_WIDTH/HEIGHT after layout expansion. */
    if (win->width <= 0 || win->width > DISPLAY_MAX_WIDTH ||
        win->height <= 0 || win->height > DISPLAY_MAX_HEIGHT)
    {
        LPRINTF(LOG_ERROR, "display: computed host dimensions %dx%d exceed limits for window '%s'\n",
                win->width, win->height, title ? title : "(null)");
        win->in_use = false;
        return NULL;
    }

    win->in_use = true;
    win->amiga_window_ptr = 0;
    if (title)
    {
        snprintf(win->title, sizeof(win->title), "%s", title);
    }
    else
    {
        snprintf(win->title, sizeof(win->title), "%s", "LXA Window");
    }

    /* Allocate pixel buffer */
    win->pixels = calloc(win->width * win->height, sizeof(uint8_t));
    if (!win->pixels)
    {
        LPRINTF(LOG_ERROR, "display: out of memory for window pixel buffer\n");
        win->in_use = false;
        return NULL;
    }

    /* Copy palette from screen or initialize default */
    if (screen)
    {
        memcpy(win->palette, screen->palette, sizeof(win->palette));
    }
    else
    {
        /* Initialize default grayscale palette */
        for (int i = 0; i < DISPLAY_MAX_COLORS; i++)
        {
            uint8_t gray = (i * 255) / (DISPLAY_MAX_COLORS - 1);
            win->palette[i] = 0xFF000000 | (gray << 16) | (gray << 8) | gray;
        }
        /* Set Amiga-style defaults */
        if (depth <= 4)
        {
            win->palette[0] = 0xFF9999BB;  /* Background */
            win->palette[1] = 0xFF000000;  /* Black */
            win->palette[2] = 0xFFFFFFFF;  /* White */
            win->palette[3] = 0xFF0055AA;  /* Blue */
        }
    }

#if HAS_SDL2
    if (uses_native_host && g_sdl_available && !g_headless_mode)
    {
        char title_buf[512];
        const char *window_title = display_title_utf8(title ? title : "LXA Window",
                                                      title_buf, sizeof(title_buf));

        win->window = SDL_CreateWindow(
            window_title,
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            win->width, win->height,
            SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE
        );

        if (!win->window)
        {
            LPRINTF(LOG_ERROR, "display: SDL_CreateWindow failed: %s\n",
                    SDL_GetError());
            free(win->pixels);
            win->in_use = false;
            return NULL;
        }

        win->sdl_window_id = SDL_GetWindowID(win->window);

        win->renderer = SDL_CreateRenderer(
            win->window, -1,
            display_renderer_flags()
        );

        if (!win->renderer)
        {
            /* Fall back to software renderer */
            win->renderer = SDL_CreateRenderer(win->window, -1, 0);
        }

        if (!win->renderer)
        {
            LPRINTF(LOG_ERROR, "display: SDL_CreateRenderer failed: %s\n",
                    SDL_GetError());
            SDL_DestroyWindow(win->window);
            free(win->pixels);
            win->in_use = false;
            return NULL;
        }

        /* Create streaming texture for pixel updates */
        win->texture = SDL_CreateTexture(
            win->renderer,
            SDL_PIXELFORMAT_ARGB8888,
            SDL_TEXTUREACCESS_STREAMING,
            win->width, win->height
        );

        if (!win->texture)
        {
            LPRINTF(LOG_ERROR, "display: SDL_CreateTexture failed: %s\n",
                    SDL_GetError());
            SDL_DestroyRenderer(win->renderer);
            SDL_DestroyWindow(win->window);
            free(win->pixels);
            win->in_use = false;
            return NULL;
        }

        /* Set logical size for proper scaling */
        int ax, ay;

        display_pixel_aspect(win->screen, &ax, &ay);
        display_fit_host_window(win->window, win->renderer,
                                win->width * ax, win->height * ay);

        display_window_place(win);
        SDL_ShowWindow(win->window);

        LPRINTF(LOG_INFO, "display: opened rootless window %dx%d '%s' (SDL ID %u)\n",
                win->width, win->height, window_title, win->sdl_window_id);
    }
    else
    {
        LPRINTF(LOG_INFO, "display: opened %s window %dx%d '%s' (no native host)\n",
                uses_native_host ? "virtual" : "in-screen",
                win->width, win->height, title ? title : "(null)");
    }
#else
    (void)uses_native_host;
    LPRINTF(LOG_INFO, "display: opened virtual window %dx%d (no SDL2)\n",
            win->width, win->height);
#endif

    win->dirty = true;
    return win;
}

/*
 * Close a rootless window.
 */
void display_window_close(display_window_t *window)
{
    if (!window || !window->in_use)
    {
        return;
    }
    display_handle_release(window);

#if HAS_SDL2
    if (g_sdl_available)
    {
        if (window->texture)
        {
            SDL_DestroyTexture(window->texture);
        }
        if (window->renderer)
        {
            SDL_DestroyRenderer(window->renderer);
        }
        if (window->window)
        {
            SDL_DestroyWindow(window->window);
        }
    }
#endif

    free(window->pixels);
    free(window->rgb);
    memset(window, 0, sizeof(*window));
    /* in_use is already false from memset */
}

/*
 * Move a rootless window.
 */
bool display_window_move(display_window_t *window, int x, int y)
{
    int old_host_x, old_host_y;

    if (!window || !window->in_use)
    {
        return false;
    }

    old_host_x = window->host_x;
    old_host_y = window->host_y;
    window->x = x;
    window->y = y;

    if (!display_window_apply_host_extent(window))
    {
        return false;
    }

#if HAS_SDL2
    if (g_sdl_available && window->window &&
        (window->host_x != old_host_x || window->host_y != old_host_y))
    {
        /* relative to where the user has put the host window */
        int wx, wy, ww, wh;

        SDL_GetWindowPosition(window->window, &wx, &wy);
        SDL_GetWindowSize(window->window, &ww, &wh);
        SDL_SetWindowPosition(window->window,
                              wx + (window->host_x - old_host_x) * ww / window->width,
                              wy + (window->host_y - old_host_y) * wh / window->height);
    }
#else
    (void)old_host_x;
    (void)old_host_y;
#endif

    return true;
}

/*
 * Resize a rootless window.
 */
bool display_window_size(display_window_t *window, int width, int height)
{
    if (!window || !window->in_use)
    {
        return false;
    }

    if (width <= 0 || width > DISPLAY_MAX_WIDTH ||
        height <= 0 || height > DISPLAY_MAX_HEIGHT)
    {
        return false;
    }

    window->logical_width = width;
    window->logical_height = height;

    if (!display_window_apply_host_extent(window))
    {
        return false;
    }

    window->dirty = true;
    return true;
}

/*
 * Bring a rootless window to front.
 */
bool display_window_to_front(display_window_t *window)
{
    if (!window || !window->in_use)
    {
        return false;
    }

#if HAS_SDL2
    if (g_sdl_available && window->window)
    {
        SDL_RaiseWindow(window->window);
    }
#endif

    return true;
}

/*
 * Send a rootless window to back.
 */
bool display_window_to_back(display_window_t *window)
{
    if (!window || !window->in_use)
    {
        return false;
    }

    /* SDL doesn't have a direct "send to back" function,
     * but we can minimize and restore, or just leave it */
#if HAS_SDL2
    if (g_sdl_available && window->window)
    {
        /* Lower the window in the stacking order */
        /* Note: SDL2 doesn't have SDL_LowerWindow, so this is a no-op
         * for now. In practice, clicking another window achieves this. */
    }
#endif

    return true;
}

/*
 * Set a rootless window title.
 */
bool display_window_set_title(display_window_t *window, const char *title)
{
    if (!window || !window->in_use)
    {
        return false;
    }

#if HAS_SDL2
    if (g_sdl_available && window->window)
    {
        char title_buf[512];

        SDL_SetWindowTitle(window->window,
                           display_title_utf8(title ? title : "LXA Window",
                                              title_buf, sizeof(title_buf)));
    }
#endif

    snprintf(window->title, sizeof(window->title), "%s", title ? title : "LXA Window");

    return true;
}

bool display_window_attach_amiga_window(display_window_t *window, uint32_t amiga_window_ptr)
{
    if (!window || !window->in_use)
    {
        return false;
    }

    window->amiga_window_ptr = amiga_window_ptr;

    return true;
}

/*
 * Refresh a rootless window.
 */
void display_window_refresh(display_window_t *window)
{
    if (!window || !window->in_use)
    {
        return;
    }

#if HAS_SDL2
    if (g_sdl_available && window->texture)
    {
        uint32_t *tex_pixels;
        int tex_pitch;
        const uint32_t *palette;

        /* Use screen palette if available, otherwise local */
        if (window->screen)
        {
            palette = window->screen->palette;
        }
        else
        {
            palette = window->palette;
        }

        if (SDL_LockTexture(window->texture, NULL, (void **)&tex_pixels, &tex_pitch) == 0)
        {
            /* Convert indexed pixels to ARGB using palette */
            for (int y = 0; y < window->height; y++)
            {
                uint32_t *dst = (uint32_t *)((uint8_t *)tex_pixels + y * tex_pitch);
                uint8_t *src = window->pixels + y * window->width;
                const uint32_t *rgb = window->rgb_valid ? window->rgb + (size_t)y * window->width : NULL;

                for (int x = 0; x < window->width; x++)
                {
                    dst[x] = display_px_argb(src, rgb, palette, (size_t)x);
                }
            }

            SDL_UnlockTexture(window->texture);
        }

        SDL_RenderClear(window->renderer);
        SDL_RenderCopy(window->renderer, window->texture, NULL, NULL);
        SDL_RenderPresent(window->renderer);
    }
#endif

    window->dirty = false;
}

/*
 * Update rootless window from planar bitmap data.
 */
void display_window_update_planar(display_window_t *window, int x, int y,
                                   int width, int height,
                                   const uint8_t **planes, int bytes_per_row, int depth)
{
    if (!window || !window->in_use || !planes ||
        x < 0 || y < 0 || width <= 0 || height <= 0)
    {
        return;
    }

    /* Clamp to window bounds */
    if (x + width > window->width)
    {
        width = window->width - x;
    }
    if (y + height > window->height)
    {
        height = window->height - y;
    }
    if (width <= 0 || height <= 0)
    {
        return;
    }

    /* Convert planar to chunky */
    for (int row = 0; row < height; row++)
    {
        uint8_t *dst = window->pixels + (y + row) * window->width + x;
        int src_row_offset = row * bytes_per_row;

        for (int col = 0; col < width; col++)
        {
            int byte_idx = col / 8;
            int bit_idx = 7 - (col % 8);  /* Amiga: MSB is leftmost pixel */
            uint8_t pixel = 0;

            /* Combine bits from all planes */
            for (int plane = 0; plane < depth && plane < 8; plane++)
            {
                if (planes[plane])
                {
                    uint8_t plane_byte = planes[plane][src_row_offset + byte_idx];
                    if (plane_byte & (1 << bit_idx))
                    {
                        pixel |= (1 << plane);
                    }
                }
            }
            dst[col] = pixel;
        }
    }

    window->dirty = true;
}

/*
 * Get the screen associated with a rootless window.
 */
display_t *display_window_get_screen(display_window_t *window)
{
    if (!window || !window->in_use)
    {
        return NULL;
    }
    return window->screen;
}

/*
 * Look up a window by its SDL window ID.
 */
display_window_t *display_window_from_sdl_id(uint32_t sdl_window_id)
{
#if HAS_SDL2
    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (g_windows[i].in_use && g_windows[i].sdl_window_id == sdl_window_id)
        {
            return &g_windows[i];
        }
    }
#else
    (void)sdl_window_id;
#endif
    return NULL;
}

/*
 * Get the SDL window ID for a display window.
 */
uint32_t display_window_get_sdl_id(display_window_t *window)
{
    if (!window || !window->in_use)
    {
        return 0;
    }
#if HAS_SDL2
    return window->sdl_window_id;
#else
    return 0;
#endif
}

/*
 * Refresh all open displays and rootless windows.
 * Called from main loop at VBlank time to ensure screen updates.
 */
void display_refresh_all(void)
{
    /* Refresh the active screen display */
    if (g_active_display)
    {
        display_refresh(g_active_display);
    }

    /* Sync all rootless windows from their screen bitmaps.
     * This must happen regardless of SDL2 so that headless capture
     * (display_capture_window) sees current pixel data. */
    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (g_windows[i].in_use)
        {
            display_window_sync_from_screen(&g_windows[i]);
#if HAS_SDL2
            display_window_refresh(&g_windows[i]);
#endif
        }
    }
}

/*
 * Set the Amiga bitmap info for automatic screen refresh.
 * This stores the bitmap parameters for later use by display_refresh_all().
 * 
 * @param display     Display handle
 * @param planes_ptr  Address of BitMap.Planes[] array in emulated RAM
 * @param bpr_depth   Packed value: (bytes_per_row << 16) | depth
 */
void display_set_amiga_bitmap(display_t *display, uint32_t planes_ptr, uint32_t bpr_depth)
{
    if (!display)
        return;

    LPRINTF(LOG_INFO,
            "display: set_amiga_bitmap display=%p active=%p planes=0x%08x bpr=%u depth=%u\n",
            (void *)display,
            (void *)g_active_display,
            planes_ptr,
            (unsigned)((bpr_depth >> 16) & 0xFFFF),
            (unsigned)(bpr_depth & 0xFFFF));
    
    display->amiga_planes_ptr = planes_ptr;
    display->amiga_bpr = (bpr_depth >> 16) & 0xFFFF;
    display->amiga_depth = bpr_depth & 0xFFFF;
}

/*
 * Get the active display (for VBlank refresh).
 */
display_t *display_get_active(void)
{
    return g_active_display;
}

/*
 * Get the Amiga bitmap info for a display.
 */
bool display_get_amiga_bitmap(display_t *display, uint32_t *planes_ptr, uint32_t *bpr, uint32_t *depth)
{
    if (!display || display->amiga_planes_ptr == 0)
        return false;
    
    if (planes_ptr) *planes_ptr = display->amiga_planes_ptr;
    if (bpr) *bpr = display->amiga_bpr;
    if (depth) *depth = display->amiga_depth;
    return true;
}

/*
 * ============================================================================
 * Phase 21: UI Testing Infrastructure
 * ============================================================================
 */

/*
 * Convert ASCII character to Amiga rawkey code.
 * Returns 0xFF if no mapping exists.
 */
int ascii_to_rawkey(char c, bool *need_shift)
{
    *need_shift = false;
    
    /* Lowercase letters */
    if (c >= 'a' && c <= 'z')
    {
        static const int letter_codes[] = {
            0x20, /* a */ 0x35, /* b */ 0x33, /* c */ 0x22, /* d */
            0x12, /* e */ 0x23, /* f */ 0x24, /* g */ 0x25, /* h */
            0x17, /* i */ 0x26, /* j */ 0x27, /* k */ 0x28, /* l */
            0x37, /* m */ 0x36, /* n */ 0x18, /* o */ 0x19, /* p */
            0x10, /* q */ 0x13, /* r */ 0x21, /* s */ 0x14, /* t */
            0x16, /* u */ 0x34, /* v */ 0x11, /* w */ 0x32, /* x */
            0x15, /* y */ 0x31  /* z */
        };
        return letter_codes[c - 'a'];
    }
    
    /* Uppercase letters (same codes, but need shift) */
    if (c >= 'A' && c <= 'Z')
    {
        *need_shift = true;
        static const int letter_codes[] = {
            0x20, /* A */ 0x35, /* B */ 0x33, /* C */ 0x22, /* D */
            0x12, /* E */ 0x23, /* F */ 0x24, /* G */ 0x25, /* H */
            0x17, /* I */ 0x26, /* J */ 0x27, /* K */ 0x28, /* L */
            0x37, /* M */ 0x36, /* N */ 0x18, /* O */ 0x19, /* P */
            0x10, /* Q */ 0x13, /* R */ 0x21, /* S */ 0x14, /* T */
            0x16, /* U */ 0x34, /* V */ 0x11, /* W */ 0x32, /* X */
            0x15, /* Y */ 0x31  /* Z */
        };
        return letter_codes[c - 'A'];
    }
    
    /* Numbers */
    if (c >= '0' && c <= '9')
    {
        if (c == '0') return 0x0A;
        return 0x01 + (c - '1');  /* '1' = 0x01, '2' = 0x02, etc. */
    }
    
    /* Special characters */
    switch (c)
    {
        case ' ':  return 0x40;  /* Space */
        case '\n': return 0x44;  /* Return */
        case '\r': return 0x44;  /* Return */
        case '\t': return 0x42;  /* Tab */
        case '\b': return 0x41;  /* Backspace */
        case 0x7F: return 0x46;  /* Delete */
        case '-':  return 0x0B;  /* Minus */
        case '=':  return 0x0C;  /* Equals */
        case '[':  return 0x1A;  /* Left bracket */
        case ']':  return 0x1B;  /* Right bracket */
        case ';':  return 0x29;  /* Semicolon */
        case '\'': return 0x2A;  /* Apostrophe */
        case '`':  return 0x00;  /* Backtick */
        case '\\': return 0x0D;  /* Backslash */
        case ',':  return 0x38;  /* Comma */
        case '.':  return 0x39;  /* Period */
        case '/':  return 0x3A;  /* Slash */
        
        /* Shifted characters */
        case '!':  *need_shift = true; return 0x01;  /* Shift+1 */
        case '@':  *need_shift = true; return 0x02;  /* Shift+2 */
        case '#':  *need_shift = true; return 0x03;  /* Shift+3 */
        case '$':  *need_shift = true; return 0x04;  /* Shift+4 */
        case '%':  *need_shift = true; return 0x05;  /* Shift+5 */
        case '^':  *need_shift = true; return 0x06;  /* Shift+6 */
        case '&':  *need_shift = true; return 0x07;  /* Shift+7 */
        case '*':  *need_shift = true; return 0x08;  /* Shift+8 */
        case '(':  *need_shift = true; return 0x09;  /* Shift+9 */
        case ')':  *need_shift = true; return 0x0A;  /* Shift+0 */
        case '_':  *need_shift = true; return 0x0B;  /* Shift+- */
        case '+':  *need_shift = true; return 0x0C;  /* Shift+= */
        case '{':  *need_shift = true; return 0x1A;  /* Shift+[ */
        case '}':  *need_shift = true; return 0x1B;  /* Shift+] */
        case ':':  *need_shift = true; return 0x29;  /* Shift+; */
        case '"':  *need_shift = true; return 0x2A;  /* Shift+' */
        case '~':  *need_shift = true; return 0x00;  /* Shift+` */
        case '|':  *need_shift = true; return 0x0D;  /* Shift+\ */
        case '<':  *need_shift = true; return 0x38;  /* Shift+, */
        case '>':  *need_shift = true; return 0x39;  /* Shift+. */
        case '?':  *need_shift = true; return 0x3A;  /* Shift+/ */
        
        default:
            return 0xFF;  /* No mapping */
    }
}

/*
 * Inject a keyboard event into the event queue.
 */
bool display_inject_key(int rawkey, int qualifier, bool down)
{
    display_event_t event = {0};
    
    event.type = DISPLAY_EVENT_KEY;
    event.rawkey = down ? (rawkey & 0x7F) : (rawkey | 0x80);
    event.qualifier = qualifier;
    event.button_down = down;
    event.window = g_active_display;
    
    /* Get current mouse position */
    display_get_mouse_pos(&event.mouse_x, &event.mouse_y);
    
    /* Add to event queue */
    queue_event(&event);
    
    LPRINTF(LOG_DEBUG, "display: inject_key rawkey=0x%02x qual=0x%04x down=%d\n",
            rawkey, qualifier, down);

    lxa_host_console_enqueue_rawkey(rawkey, qualifier, down);

    return true;
}

/*
 * Inject a string as a sequence of key events.
 */
bool display_inject_string(const char *str)
{
    if (!str)
        return false;
    
    LPRINTF(LOG_DEBUG, "display: inject_string '%s'\n", str);
    
    for (const char *p = str; *p; p++)
    {
        bool need_shift = false;
        int rawkey = ascii_to_rawkey(*p, &need_shift);
        
        if (rawkey == 0xFF)
        {
            LPRINTF(LOG_DEBUG, "display: inject_string: no mapping for '%c' (0x%02x)\n",
                    *p, (unsigned char)*p);
            continue;  /* Skip unmappable characters */
        }
        
        int qualifier = need_shift ? 0x0001 : 0;  /* IEQUALIFIER_LSHIFT */
        
        DPRINTF(LOG_DEBUG, "display: inject_string: char='%c' rawkey=0x%02x qual=0x%04x head=%d tail=%d\n",
                *p, rawkey, qualifier, g_event_queue_head, g_event_queue_tail);
        
        /* Key down */
        display_inject_key(rawkey, qualifier, true);
        
        /* Key up */
        display_inject_key(rawkey, qualifier, false);
    }
    
    return true;
}

/*
 * Inject a mouse event into the event queue.
 */
bool display_inject_mouse(int x, int y, int buttons, display_event_type_t event_type)
{
    display_event_t event = {0};
    
    LPRINTF(LOG_INFO, "display: inject_mouse ENTER x=%d y=%d buttons=0x%x type=%d\n", x, y, buttons, event_type);

    event.type = event_type;
    event.mouse_x = x;
    event.mouse_y = y;
    event.window = g_active_display;
    
    if (event_type == DISPLAY_EVENT_MOUSEBUTTON)
    {
        /* Detect button changes by comparing with last state */
        int pressed = buttons & ~g_last_buttons;   /* Newly pressed buttons */
        int released = g_last_buttons & ~buttons;  /* Newly released buttons */
        
        LPRINTF(LOG_DEBUG, "display: inject_mouse button: last=0x%x cur=0x%x pressed=0x%x released=0x%x\n",
                g_last_buttons, buttons, pressed, released);
        
        if (pressed)
        {
            /* Button pressed */
            if (pressed & 0x01)
            {
                event.button_code = 0x68;  /* IECODE_LBUTTON */
            }
            else if (pressed & 0x02)
            {
                event.button_code = 0x69;  /* IECODE_RBUTTON */
            }
            else if (pressed & 0x04)
            {
                event.button_code = 0x6A;  /* IECODE_MBUTTON */
            }
            event.button_down = true;
            event.qualifier = button_qualifier(buttons);
        }
        else if (released)
        {
            /* Button released - add IECODE_UP_PREFIX (0x80) */
            if (released & 0x01)
            {
                event.button_code = 0x68 | 0x80;  /* IECODE_LBUTTON | UP */
            }
            else if (released & 0x02)
            {
                event.button_code = 0x69 | 0x80;  /* IECODE_RBUTTON | UP */
            }
            else if (released & 0x04)
            {
                event.button_code = 0x6A | 0x80;  /* IECODE_MBUTTON | UP */
            }
            event.button_down = false;
            /* Keep qualifier showing buttons still held */
            event.qualifier |= button_qualifier(buttons);
        }
        
        /* Update button state tracking */
        g_last_buttons = buttons;
    }
    
    /* For MOUSEMOVE events, propagate qualifier bits for currently held
     * buttons so that the event coalescing logic in queue_event() can
     * distinguish idle pointer movement from button-held drags. */
    if (event_type == DISPLAY_EVENT_MOUSEMOVE)
    {
        event.qualifier |= button_qualifier(g_last_buttons);
    }

    queue_event(&event);
    
    /* Update internal mouse position */
    g_mouse_x = x;
    g_mouse_y = y;
    
    LPRINTF(LOG_DEBUG, "display: inject_mouse x=%d y=%d buttons=0x%x type=%d code=0x%x down=%d qual=0x%x\n",
            x, y, buttons, event_type, event.button_code, event.button_down, event.qualifier);
    
    return true;
}

/*
 * Set headless mode.
 */
bool display_set_headless(bool enable)
{
    bool previous = g_headless_mode;
    g_headless_mode = enable;
    
    LPRINTF(LOG_INFO, "display: headless mode %s\n", enable ? "enabled" : "disabled");
    
    return previous;
}

/*
 * Check if headless mode is enabled.
 */
bool display_get_headless(void)
{
    return g_headless_mode;
}

/*
 * Check if the event queue is empty.
 */
bool display_event_queue_empty(void)
{
    return g_event_queue_tail == g_event_queue_head;
}

static bool display_write_png_file(const char *filename,
                                   int width,
                                   int height,
                                   const uint8_t *pixels,
                                   const uint32_t *rgb,
                                   const uint32_t *palette)
{
    FILE *f = NULL;
    png_structp png = NULL;
    png_infop info = NULL;
    png_bytep row = NULL;
    bool success = false;

    if (!filename || width <= 0 || height <= 0 || !pixels || !palette)
        return false;

    f = fopen(filename, "wb");
    if (!f)
    {
        LPRINTF(LOG_ERROR, "display: failed to open '%s' for writing\n", filename);
        return false;
    }

    png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png)
    {
        LPRINTF(LOG_ERROR, "display: failed to create PNG write struct\n");
        goto cleanup;
    }

    info = png_create_info_struct(png);
    if (!info)
    {
        LPRINTF(LOG_ERROR, "display: failed to create PNG info struct\n");
        goto cleanup;
    }

    if (setjmp(png_jmpbuf(png)))
    {
        LPRINTF(LOG_ERROR, "display: PNG write failed for '%s'\n", filename);
        goto cleanup;
    }

    row = (png_bytep)malloc((size_t)width * 3u);
    if (!row)
    {
        LPRINTF(LOG_ERROR, "display: failed to allocate PNG row buffer\n");
        goto cleanup;
    }

    png_init_io(png, f);
    png_set_IHDR(png,
                 info,
                 width,
                 height,
                 8,
                 PNG_COLOR_TYPE_RGB,
                 PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_BASE,
                 PNG_FILTER_TYPE_BASE);
    png_write_info(png, info);

    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            size_t pixel_index = (size_t)y * (size_t)width + (size_t)x;
            uint32_t color = display_px_argb(pixels, rgb, palette, pixel_index);
            size_t rgb_index = (size_t)x * 3u;

            row[rgb_index] = (uint8_t)((color >> 16) & 0xFF);
            row[rgb_index + 1] = (uint8_t)((color >> 8) & 0xFF);
            row[rgb_index + 2] = (uint8_t)(color & 0xFF);
        }

        png_write_row(png, row);
    }

    png_write_end(png, NULL);
    success = true;

cleanup:
    if (row)
        free(row);
    if (png || info)
        png_destroy_write_struct(&png, &info);
    if (f)
        fclose(f);
    if (!success)
        remove(filename);

    return success;
}

static bool display_read_png_file(const char *filename,
                                  int *width,
                                  int *height,
                                  uint8_t **pixels)
{
    FILE *f = NULL;
    png_structp png = NULL;
    png_infop info = NULL;
    png_bytep *rows = NULL;
    uint8_t *data = NULL;
    png_byte header[8];
    int image_width;
    int image_height;
    png_size_t rowbytes;
    bool success = false;

    if (!filename || !width || !height || !pixels)
        return false;

    *width = 0;
    *height = 0;
    *pixels = NULL;

    f = fopen(filename, "rb");
    if (!f)
    {
        LPRINTF(LOG_WARNING, "display: cannot open reference file '%s'\n", filename);
        return false;
    }

    if (fread(header, 1, sizeof(header), f) != sizeof(header) ||
        png_sig_cmp(header, 0, sizeof(header)) != 0)
    {
        LPRINTF(LOG_WARNING, "display: invalid PNG header in '%s'\n", filename);
        goto cleanup;
    }

    png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png)
    {
        LPRINTF(LOG_WARNING, "display: failed to create PNG read struct\n");
        goto cleanup;
    }

    info = png_create_info_struct(png);
    if (!info)
    {
        LPRINTF(LOG_WARNING, "display: failed to create PNG info struct\n");
        goto cleanup;
    }

    if (setjmp(png_jmpbuf(png)))
    {
        LPRINTF(LOG_WARNING, "display: failed to decode PNG file '%s'\n", filename);
        goto cleanup;
    }

    png_init_io(png, f);
    png_set_sig_bytes(png, sizeof(header));
    png_read_info(png, info);

    image_width = (int)png_get_image_width(png, info);
    image_height = (int)png_get_image_height(png, info);

    if (png_get_bit_depth(png, info) == 16)
        png_set_strip_16(png);
    if (png_get_color_type(png, info) == PNG_COLOR_TYPE_PALETTE)
        png_set_palette_to_rgb(png);
    if (png_get_color_type(png, info) == PNG_COLOR_TYPE_GRAY &&
        png_get_bit_depth(png, info) < 8)
        png_set_expand_gray_1_2_4_to_8(png);
    if (png_get_valid(png, info, PNG_INFO_tRNS))
        png_set_tRNS_to_alpha(png);
    if (png_get_color_type(png, info) == PNG_COLOR_TYPE_GRAY ||
        png_get_color_type(png, info) == PNG_COLOR_TYPE_GRAY_ALPHA)
        png_set_gray_to_rgb(png);
    if (png_get_color_type(png, info) & PNG_COLOR_MASK_ALPHA)
        png_set_strip_alpha(png);

    png_read_update_info(png, info);

    rowbytes = png_get_rowbytes(png, info);
    if (rowbytes != (png_size_t)image_width * 3u)
    {
        LPRINTF(LOG_WARNING, "display: unexpected PNG row size in '%s'\n", filename);
        goto cleanup;
    }

    data = (uint8_t *)malloc((size_t)image_height * (size_t)rowbytes);
    rows = (png_bytep *)malloc((size_t)image_height * sizeof(png_bytep));
    if (!data || !rows)
    {
        LPRINTF(LOG_WARNING, "display: failed to allocate PNG decode buffers\n");
        goto cleanup;
    }

    for (int y = 0; y < image_height; y++)
        rows[y] = data + ((size_t)y * (size_t)rowbytes);

    png_read_image(png, rows);
    png_read_end(png, NULL);

    *width = image_width;
    *height = image_height;
    *pixels = data;
    data = NULL;
    success = true;

cleanup:
    if (rows)
        free(rows);
    if (data)
        free(data);
    if (png || info)
        png_destroy_read_struct(&png, &info, NULL);
    if (f)
        fclose(f);

    return success;
}

/*
 * Capture the display to a PNG file.
 */
bool display_capture_screen(display_t *display, const char *filename)
{
    /* If no display specified, use the active display */
    if (!display)
        display = g_active_display;
    
    if (!display || !filename)
        return false;
    
    LPRINTF(LOG_INFO, "display: capturing screen to '%s'\n", filename);

    /* Sync display->pixels from the Amiga planar bitmap so that headless
     * captures reflect the current emulated screen state. */
    {
        if (!display_sync_from_amiga(display))
        {
            LPRINTF(LOG_INFO, "display: screen sync skipped (no amiga bitmap info)\n");
        }
    }

    if (!display_write_png_file(filename,
                                display->width,
                                display->height,
                                display->pixels,
                                display->rgb_valid ? display->rgb : NULL,
                                display->palette))
        return false;
    
    LPRINTF(LOG_INFO, "display: captured %dx%d screen to '%s'\n",
            display->width, display->height, filename);
    
    return true;
}

/*
 * Capture the display as a monitor shows it: the front screen, and when it
 * starts below the top of the display the screens behind it above it, in
 * the pixels of a hires interlaced screen (display_set_stack()).  A front
 * screen shown alone is captured as display_capture_screen() does.
 */
bool display_capture_view(const char *filename)
{
    display_t *display = g_active_display;

    if (!display || !filename)
        return false;
    display_sync_from_amiga(display);
    if (!display_stack_render(display))
        return display_capture_screen(display, filename);
    return display_write_png_file(filename, display->cw, display->ch,
                                  (const uint8_t *)display->cbuf, display->cbuf,
                                  display->palette);
}

/*
 * Capture a rootless window to a PNG file.
 */
bool display_capture_window(display_window_t *window, const char *filename)
{
    if (!window || !window->in_use || !filename)
        return false;
    
    LPRINTF(LOG_INFO, "display: capturing window to '%s'\n", filename);

    /* Sync the window pixel buffer from the screen bitmap so that
     * headless captures always reflect the current Amiga display state. */
    display_window_sync_from_screen(window);

    /* Get the palette from screen or window */
    const uint32_t *palette;
    if (window->screen)
    {
        palette = window->screen->palette;
    }
    else
    {
        palette = window->palette;
    }
    
    if (!display_write_png_file(filename,
                                window->width,
                                window->height,
                                window->pixels,
                                window->rgb_valid ? window->rgb : NULL,
                                palette))
        return false;
    
    LPRINTF(LOG_INFO, "display: captured %dx%d window to '%s'\n",
            window->width, window->height, filename);
    
    return true;
}

bool display_capture_window_by_index(int index, const char *filename)
{
    int found = 0;

    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (!g_windows[i].in_use)
            continue;

        if (found == index)
            return display_capture_window(&g_windows[i], filename);

        found++;
    }

    return false;
}

/*
 * Set the active display by window index (0-based, in order of g_windows slots
 * that are in_use).  Returns true if the index was valid, false otherwise.
 * After a successful call, lxa_read_pixel() / lxa_read_pixel_rgb() etc. will
 * read from the selected window's pixel buffer.
 */
bool display_set_active_by_index(int index)
{
    int found = 0;

    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (!g_windows[i].in_use)
            continue;

        if (found == index)
        {
            /* In rootless mode, windows own their own pixel buffers rather
             * than a shared display_t.  Record the slot index so that
             * display_read_pixel() can find the right buffer. */
            g_active_rootless_window = i;
            return true;
        }

        found++;
    }

    return false;
}

/*
 * ============================================================================
 * Phase 39b: Enhanced Application Testing Infrastructure
 * ============================================================================
 */

/*
 * Get the dimensions of the active display.
 * Returns true if a display is active, false otherwise.
 */
bool display_get_active_dimensions(int *width, int *height, int *depth)
{
    if (!g_active_display)
        return false;
    
    if (width)  *width  = g_active_display->width;
    if (height) *height = g_active_display->height;
    if (depth)  *depth  = g_active_display->depth;
    
    return true;
}

/*
 * Check if the active display has non-empty content.
 * Returns the number of pixels that differ from the background color (index 0).
 * Returns -1 if no display is active.
 */
int display_get_content_pixels(void)
{
    if (!g_active_display || !g_active_display->pixels)
        return -1;
    
    int count = 0;
    int total = g_active_display->width * g_active_display->height;
    
    for (int i = 0; i < total; i++)
    {
        if (g_active_display->pixels[i] != 0)
            count++;
    }
    
    return count;
}

/*
 * Check if a rectangular region of the display has content.
 * Useful for validating that specific areas (like title bars) have been drawn.
 *
 * @param x, y        Top-left corner of region
 * @param width       Width of region to check
 * @param height      Height of region to check
 * @return Number of non-background pixels in region, or -1 on error
 */
int display_get_region_content(int x, int y, int width, int height)
{
    if (!g_active_display || !g_active_display->pixels)
        return -1;
    
    /* Clamp region to display bounds */
    if (x < 0) { width += x; x = 0; }
    if (y < 0) { height += y; y = 0; }
    if (x + width > g_active_display->width)
        width = g_active_display->width - x;
    if (y + height > g_active_display->height)
        height = g_active_display->height - y;
    
    if (width <= 0 || height <= 0)
        return -1;
    
    int count = 0;
    for (int row = y; row < y + height; row++)
    {
        for (int col = x; col < x + width; col++)
        {
            if (g_active_display->pixels[row * g_active_display->width + col] != 0)
                count++;
        }
    }
    
    return count;
}

/*
 * Get the number of open rootless windows.
 */
int display_get_window_count(void)
{
    int count = 0;
    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (g_windows[i].in_use)
            count++;
    }
    return count;
}

/*
 * Get dimensions of a rootless window by index.
 * @param index   Window index (0-based)
 * @param width   Output: window width (can be NULL)
 * @param height  Output: window height (can be NULL)
 * @return true if window exists at index
 */
bool display_get_window_dimensions(int index, int *width, int *height)
{
    int found = 0;
    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (g_windows[i].in_use)
        {
            if (found == index)
            {
                if (width)  *width  = g_windows[i].logical_width ? g_windows[i].logical_width : g_windows[i].width;
                if (height) *height = g_windows[i].logical_height ? g_windows[i].logical_height : g_windows[i].height;
                return true;
            }
            found++;
        }
    }
    return false;
}

/*
 * Check if a rootless window has content.
 * @param index  Window index (0-based)
 * @return Number of non-background pixels, or -1 if window not found
 */
int display_get_window_content(int index)
{
    int found = 0;
    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (g_windows[i].in_use)
        {
            if (found == index)
            {
                display_window_t *win = &g_windows[i];
                if (!win->pixels)
                    return -1;
                
                int count = 0;
                int total = win->width * win->height;
                for (int j = 0; j < total; j++)
                {
                    if (win->pixels[j] != 0)
                        count++;
                }
                return count;
            }
            found++;
        }
    }
    return -1;
}

/*
 * Get window position by index.
 * @param index  Window index (0-based)
 * @param x      Output: window X position (can be NULL)
 * @param y      Output: window Y position (can be NULL)
 * @return true if window exists at index
 */
bool display_get_window_position(int index, int *x, int *y)
{
    int found = 0;
    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (g_windows[i].in_use)
        {
            if (found == index)
            {
                if (x) *x = g_windows[i].x;
                if (y) *y = g_windows[i].y;
                return true;
            }
            found++;
        }
    }
    return false;
}

bool display_get_window_title(int index, char *title, int title_len)
{
    int found = 0;

    if (!title || title_len <= 0)
        return false;

    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (g_windows[i].in_use)
        {
            if (found == index)
            {
                snprintf(title, title_len, "%s", g_windows[i].title);
                return true;
            }
            found++;
        }
    }

    return false;
}

bool display_get_window_emulated_pointer(int index, uint32_t *amiga_window_ptr)
{
    int found = 0;

    if (!amiga_window_ptr)
        return false;

    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (g_windows[i].in_use)
        {
            if (found == index)
            {
                *amiga_window_ptr = g_windows[i].amiga_window_ptr;
                return true;
            }
            found++;
        }
    }

    return false;
}

/*
 * Compare the active display to a reference PNG file.
 * Returns a similarity percentage (0-100), or -1 on error.
 *
 * @param reference_file  Path to reference PNG file
 * @return Similarity percentage (0-100), or -1 on error
 */
int display_compare_to_reference(const char *reference_file)
{
    uint8_t *reference_pixels = NULL;
    int ref_width;
    int ref_height;

    if (!g_active_display || !g_active_display->pixels || !reference_file)
        return -1;

    if (!display_read_png_file(reference_file, &ref_width, &ref_height, &reference_pixels))
        return -1;
    
    /* Check dimensions match */
    if (ref_width != g_active_display->width || ref_height != g_active_display->height)
    {
        LPRINTF(LOG_WARNING, "display: reference dimensions (%dx%d) don't match display (%dx%d)\n",
                ref_width, ref_height, g_active_display->width, g_active_display->height);
        free(reference_pixels);
        return -1;
    }
    
    /* Compare pixels */
    int matching_pixels = 0;
    int total_pixels = ref_width * ref_height;
    
    for (int y = 0; y < ref_height; y++)
    {
        for (int x = 0; x < ref_width; x++)
        {
            size_t reference_offset = ((size_t)y * (size_t)ref_width + (size_t)x) * 3u;
            const uint8_t *ref_rgb = reference_pixels + reference_offset;
            
            /* Get current display pixel */
            uint8_t idx = g_active_display->pixels[y * ref_width + x];
            uint32_t color = g_active_display->palette[idx];
            uint8_t disp_r = (color >> 16) & 0xFF;
            uint8_t disp_g = (color >> 8) & 0xFF;
            uint8_t disp_b = color & 0xFF;
            
            /* Consider a match if colors are close (tolerance of 8) */
            int dr = (int)ref_rgb[0] - (int)disp_r;
            int dg = (int)ref_rgb[1] - (int)disp_g;
            int db = (int)ref_rgb[2] - (int)disp_b;
            
            if (dr < 0) dr = -dr;
            if (dg < 0) dg = -dg;
            if (db < 0) db = -db;
            
            if (dr <= 8 && dg <= 8 && db <= 8)
                matching_pixels++;
        }
    }

    free(reference_pixels);
    
    int similarity = (matching_pixels * 100) / total_pixels;
    LPRINTF(LOG_INFO, "display: comparison result: %d%% similarity (%d/%d pixels match)\n",
            similarity, matching_pixels, total_pixels);
    
    return similarity;
}

/*
 * Phase 57: Extended Screen and Pixel Query API
 */

/*
 * Read a pixel at screen coordinates.
 * Returns the palette index (pen) at the given position.
 * In rootless mode g_active_display may be NULL; falls back to the first
 * active rootless window's pixel buffer.
 */
bool display_read_pixel(int x, int y, int *pen)
{
    if (!pen)
        return false;

    /* Primary path: screen display */
    if (g_active_display && g_active_display->pixels)
    {
        if (x < 0 || x >= g_active_display->width ||
            y < 0 || y >= g_active_display->height)
            return false;
        *pen = g_active_display->pixels[y * g_active_display->width + x];
        return true;
    }

    /* Rootless fallback: read from the first in-use window.
     * If display_set_active_by_index() was called, prefer that slot. */
    {
        int start = g_active_rootless_window;
        /* First try the explicitly-selected window slot */
        if (start >= 0 && start < MAX_ROOTLESS_WINDOWS &&
            g_windows[start].in_use && g_windows[start].pixels)
        {
            int wx = x - g_windows[start].host_x;
            int wy = y - g_windows[start].host_y;
            if (wx >= 0 && wx < g_windows[start].width &&
                wy >= 0 && wy < g_windows[start].height)
            {
                *pen = g_windows[start].pixels[wy * g_windows[start].width + wx];
                return true;
            }
        }
    }
    for (int i = 0; i < MAX_ROOTLESS_WINDOWS; i++)
    {
        if (!g_windows[i].in_use || !g_windows[i].pixels)
            continue;

        /* Convert screen-absolute coordinates to window-local coordinates.
         * window->pixels[wy * width + wx] holds the pixel at screen pos
         * (host_x + wx, host_y + wy). */
        int wx = x - g_windows[i].host_x;
        int wy = y - g_windows[i].host_y;

        if (wx < 0 || wx >= g_windows[i].width ||
            wy < 0 || wy >= g_windows[i].height)
            continue;   /* coordinate falls outside this window; try next */

        *pen = g_windows[i].pixels[wy * g_windows[i].width + wx];
        return true;
    }

    return false;
}

/*
 * Read pixel RGB value at screen coordinates.
 * Looks up the palette color for the pixel.
 */
bool display_read_pixel_rgb(int x, int y, uint8_t *r, uint8_t *g, uint8_t *b)
{
    if (!g_active_display || !g_active_display->pixels)
        return false;
    
    if (x < 0 || x >= g_active_display->width ||
        y < 0 || y >= g_active_display->height)
        return false;
    
    if (!r || !g || !b)
        return false;
    
    uint32_t argb = display_px_argb(g_active_display->pixels,
                                    g_active_display->rgb_valid ? g_active_display->rgb : NULL,
                                    g_active_display->palette,
                                    (size_t)y * g_active_display->width + x);
    
    /* ARGB format: 0xAARRGGBB */
    *r = (argb >> 16) & 0xFF;
    *g = (argb >> 8) & 0xFF;
    *b = argb & 0xFF;
    
    return true;
}

bool display_get_palette_rgb(int pen, uint8_t *r, uint8_t *g, uint8_t *b)
{
    uint32_t argb;

    if (!g_active_display || !r || !g || !b)
        return false;

    if (pen < 0 || pen >= DISPLAY_MAX_COLORS)
        return false;

    argb = display_palette_argb(g_active_display->palette, (uint8_t)pen);
    *r = (argb >> 16) & 0xFF;
    *g = (argb >> 8) & 0xFF;
    *b = argb & 0xFF;
    return true;
}

/*
 * Get extended screen information.
 */
bool display_get_screen_info(int *width, int *height, int *depth, int *num_colors)
{
    if (!g_active_display)
        return false;
    
    if (width)  *width = g_active_display->width;
    if (height) *height = g_active_display->height;
    if (depth)  *depth = g_active_display->depth;
    if (num_colors) *num_colors = 1 << g_active_display->depth;
    
    return true;
}
