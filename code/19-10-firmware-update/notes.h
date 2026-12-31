#ifndef NOTES_H
#define NOTES_H

#include <stdint.h>

#include "image.h"

/* Each place has a sector of its own for notes. Without erasing, a bit can only
   change from 1 to 0. */
struct notes {
    uint32_t magic;
    uint32_t tries;                             /* each try deletes one bit */
    uint32_t confirmed;                         /* 0: yes. Erased: no */
};

/* 0x1C000 for A, 0x1D000 for B */
#define NOTES(place) ((volatile struct notes *)(0x1C000 + 0x1000 * (uint32_t)(place)))
#define NOTES_MAGIC 0x45544F4Eu

/* On a real chip, this goes over the flash controller. */
static inline void flash_write(volatile uint32_t *place, uint32_t value)
{
    *place &= value;                            /* only from 1 to 0 */
}

static inline uint32_t tries_of(int place)
{
    uint32_t n = 0;

    while (n < 32 && (NOTES(place)->tries >> n & 1) == 0) {
        n++;
    }
    return n;
}

#endif
