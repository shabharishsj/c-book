#include <stdio.h>
#include "cache.h"

enum { BUFFER = 0, SIZE = 20, COUNTER = 24 };   /* the counter is in the same line */

int main(void)
{
    core_write(COUNTER, 41);
    cache_clean(COUNTER, 1);
    core_write(COUNTER, 42);                    /* so far only in the cache */

    dma_write(BUFFER, 'x');                     /* the DMA receives something */
    cache_invalidate(BUFFER, SIZE);             /* BROKEN: hits the neighbour, too */
    printf("buffer: %c, counter: %d\n", core_read(BUFFER), core_read(COUNTER));
    return 0;
}
