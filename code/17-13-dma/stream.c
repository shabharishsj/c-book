#include <stdio.h>
#include "dma.h"

enum { HALF = 4, WHOLE = 2 * HALF };

static volatile uint16_t adc_data;
static volatile uint16_t buffer[WHOLE];

static unsigned int sum_of(int from)
{
    unsigned int sum = 0;

    for (int i = from; i < from + HALF; i++) {
        sum += buffer[i];
    }
    return sum;
}

/* On the chip: the interrupt handler. */
static void handler(struct dma *d)
{
    if (d->flags & DMA_HALF) {
        d->flags &= ~(uint32_t)DMA_HALF;
        printf("first half:  %u\n", sum_of(0));
    }
    if (d->flags & DMA_COMPLETE) {
        d->flags &= ~(uint32_t)DMA_COMPLETE;
        printf("second half: %u\n", sum_of(HALF));
    }
}

int main(void)
{
    struct dma d = {0};

    dma_start(&d, &adc_data, buffer, WHOLE, DMA_WIDTH_2 | DMA_DEST_MOVES | DMA_CIRCULAR);
    for (uint16_t value = 1; value <= 16; value++) {
        adc_data = value;
        dma_request(&d);
        handler(&d);
    }
    return 0;
}
