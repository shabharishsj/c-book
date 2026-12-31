#ifndef CACHE_H
#define CACHE_H

#include <stdint.h>

/* A simulated RAM with a data cache in front of it. The core goes through
   the cache, the DMA does not. */

enum { RAM_SIZE = 256, LINE = 32 };

uint8_t core_read(unsigned int address);
void core_write(unsigned int address, uint8_t value);

uint8_t dma_read(unsigned int address);
void dma_write(unsigned int address, uint8_t value);

/* Writes changed lines back into the RAM. */
void cache_clean(unsigned int address, unsigned int size);

/* Forgets lines, without writing them back. */
void cache_invalidate(unsigned int address, unsigned int size);

#endif
