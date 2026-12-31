#include <stdio.h>
#include "dma.h"

enum { SIZE = 8 };

static volatile char uart_data;
static volatile char ring[SIZE];
static struct dma d;
static uint32_t out;

/* Called now and then, or when the wire has been quiet for a moment. */
static void take_all(void)
{
    uint32_t in = (SIZE - d.count) % SIZE;

    printf("got \"");
    while (out != in) {
        putchar(ring[out]);
        out = (out + 1) % SIZE;
    }
    printf("\"\n");
}

static void somebody_sends(const char *text)
{
    for (; *text != '\0'; text++) {
        uart_data = *text;
        dma_request(&d);
    }
}

int main(void)
{
    dma_start(&d, &uart_data, ring, SIZE, DMA_WIDTH_1 | DMA_DEST_MOVES | DMA_CIRCULAR);
    somebody_sends("stop");
    take_all();
    somebody_sends("status");
    take_all();
    take_all();
    somebody_sends("off");
    take_all();
    return 0;
}
