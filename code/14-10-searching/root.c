#include <stdint.h>
#include <stdio.h>

/* The whole part of the square root. */
static uint32_t whole_root(uint32_t n)
{
    uint32_t low = 0;
    uint32_t high = 65536;              /* its square is larger than every uint32_t */

    while (low < high) {
        uint32_t middle = low + (high - low) / 2;

        if ((uint64_t)middle * middle > n) {
            high = middle;
        } else {
            low = middle + 1;
        }
    }
    return low - 1;                     /* the last one that said "no" */
}

int main(void)
{
    printf("%u %u %u %u\n", (unsigned int)whole_root(0), (unsigned int)whole_root(99),
           (unsigned int)whole_root(100), (unsigned int)whole_root(UINT32_MAX));
    return 0;
}
