/* lxa_gfxhost.h - pixel loops of graphics.library done by the host */
#ifndef LXA_GFXHOST_H
#define LXA_GFXHOST_H

#include <stdint.h>

/* flags (the same values in lxa_graphics.c) */
#define GFXHOST_JAM2        1
#define GFXHOST_COMPLEMENT  2
#define GFXHOST_INVERS      4

void gfxhost_glyphs(uint32_t args);
void gfxhost_template(uint32_t args);
void gfxhost_line(uint32_t args);
uint32_t gfxhost_fill(uint32_t args);
uint32_t gfxhost_pixel(uint32_t rp, int x, int y, uint32_t read);
void gfxhost_minterms(uint32_t rp);
void gfxhost_areamask(uint32_t args);
uint32_t gfxhost_floodmask(uint32_t args);

#endif
