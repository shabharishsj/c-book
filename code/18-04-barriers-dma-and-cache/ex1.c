#include <stdio.h>
#include "cache.h"

int main(void)
{
    core_write(0, 1);
    printf("%d %d\n", core_read(0), dma_read(0));
    cache_clean(0, 1);
    dma_write(0, 2);
    printf("%d %d\n", core_read(0), dma_read(0));
    core_write(5, 9);
    cache_clean(5, 1);
    printf("%d %d\n", core_read(0), dma_read(0));
    return 0;
}
