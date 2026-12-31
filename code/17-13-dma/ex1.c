#include <stdio.h>
#include "dma.h"

int main(void)
{
    static const uint8_t source[4] = {1, 2, 3, 4};
    static uint8_t dest[4];
    struct dma d = {0};

    dma_start(&d, source, dest, 3, DMA_WIDTH_1 | DMA_SOURCE_MOVES | DMA_DEST_MOVES);
    for (int i = 0; i < 5; i++) {
        dma_request(&d);
    }
    printf("%u %u %u %u, still %u\n", dest[0], dest[1], dest[2], dest[3], (unsigned)d.count);
    return 0;
}
