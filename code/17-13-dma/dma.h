#ifndef DMA_H
#define DMA_H

#include <stdint.h>

/* One channel. The addresses are pointers here, so that it runs on the PC. */
struct dma {
    const volatile void *source;
    volatile void *dest;
    uint32_t count;                     /* elements still to come */
    uint32_t control;
    uint32_t flags;                     /* set by the hardware */
};

enum {
    DMA_ON = 1u << 0,
    DMA_WIDTH_1 = 0u << 1,              /* bytes for each element */
    DMA_WIDTH_2 = 1u << 1,
    DMA_WIDTH_4 = 2u << 1,
    DMA_SOURCE_MOVES = 1u << 3,
    DMA_DEST_MOVES = 1u << 4,
    DMA_CIRCULAR = 1u << 5              /* at the end, begin again */
};

enum { DMA_HALF = 1u << 0, DMA_COMPLETE = 1u << 1 };    /* flags */

void dma_start(struct dma *d, const volatile void *source, volatile void *dest,
               uint32_t count, uint32_t control);

/* The hardware: a peripheral asks for one element. */
void dma_request(struct dma *d);

#endif
