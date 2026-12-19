#ifndef HAVE_AMIGA_IEEE_H
#define HAVE_AMIGA_IEEE_H

#include <stdint.h>

/*
 * Arithmetic of the Amiga's double precision libraries on IEEE bit patterns. They do
 * not round to nearest as the host does, see amiga_ieee.c.
 */
uint64_t amiga_ieeedp_add(uint64_t a, uint64_t b);
uint64_t amiga_ieeedp_sub(uint64_t a, uint64_t b);
uint64_t amiga_ieeedp_mul(uint64_t a, uint64_t b);
uint64_t amiga_ieeedp_div(uint64_t a, uint64_t b);
uint32_t amiga_ieeedp_to_single(uint64_t a);

#endif
