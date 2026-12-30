#include <stdint.h>
#include <stdio.h>

static int count_ones(uint32_t x)
{
    x = (x & 0x55555555) + (x >> 1 & 0x55555555);       /* 16 counters of 2 bits */
    x = (x & 0x33333333) + (x >> 2 & 0x33333333);       /*  8 counters of 4 bits */
    x = (x & 0x0F0F0F0F) + (x >> 4 & 0x0F0F0F0F);       /*  4 counters of 8 bits */
    return (int)(x * 0x01010101 >> 24);                 /* add all four */
}

int main(void)
{
    printf("%d\n", count_ones(0x68));
    printf("%d\n", count_ones(UINT32_MAX));
    return 0;
}
