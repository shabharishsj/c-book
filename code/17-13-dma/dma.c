#include <string.h>
#include "dma.h"

/* What the hardware remembers, but does not show. One channel is enough here. */
static struct {
    const volatile unsigned char *source;
    volatile unsigned char *dest;
    uint32_t count;
} begin;

static uint32_t done;

void dma_start(struct dma *d, const volatile void *source, volatile void *dest,
               uint32_t count, uint32_t control)
{
    d->control = 0;                             /* off while we change it */
    d->source = source;
    d->dest = dest;
    d->count = count;
    d->flags = 0;
    begin.source = source;
    begin.dest = dest;
    begin.count = count;
    done = 0;
    d->control = control | DMA_ON;              /* on: the last step */
}

void dma_request(struct dma *d)
{
    uint32_t width = 1u << (d->control >> 1 & 3u);      /* bits 1 and 2: 1, 2 or 4 */
    uint32_t source_step = d->control & DMA_SOURCE_MOVES ? done * width : 0;
    uint32_t dest_step = d->control & DMA_DEST_MOVES ? done * width : 0;

    if ((d->control & DMA_ON) == 0 || d->count == 0) {
        return;
    }
    for (uint32_t i = 0; i < width; i++) {
        begin.dest[dest_step + i] = begin.source[source_step + i];
    }
    done++;
    d->count--;
    if (done == begin.count / 2) {
        d->flags |= DMA_HALF;
    }
    if (d->count == 0) {
        d->flags |= DMA_COMPLETE;
        if (d->control & DMA_CIRCULAR) {
            d->count = begin.count;
            done = 0;
        } else {
            d->control &= ~(uint32_t)DMA_ON;
        }
    }
}
