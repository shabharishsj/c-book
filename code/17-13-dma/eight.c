#include <stdio.h>
#include "dma.h"

enum { COUNT = 8 };

static volatile uint16_t adc_data;              /* the register of the ADC */

int main(void)
{
    static uint16_t buffer[COUNT];              /* not on the stack: a good habit */
    struct dma d = {0};
    int calculated = 0;

    dma_start(&d, &adc_data, buffer, COUNT, DMA_WIDTH_2 | DMA_DEST_MOVES);
    for (uint16_t value = 100; (d.flags & DMA_COMPLETE) == 0; value += 11) {
        adc_data = value;                       /* the ADC measures ... */
        dma_request(&d);                        /* ... and calls the DMA */
        calculated++;                           /* meanwhile, we do something else */
    }
    printf("meanwhile: %d other things done\n", calculated);
    for (int i = 0; i < COUNT; i++) {
        printf("%u ", (unsigned)buffer[i]);
    }
    printf("\n");
    return 0;
}
