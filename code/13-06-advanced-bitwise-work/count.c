#include <stdint.h>
#include <stdio.h>

static int count_ones(uint32_t x)
{
    int count = 0;

    while (x != 0) {
        x &= x - 1;                     /* delete the lowest 1 */
        count++;
    }
    return count;
}

int main(void)
{
    printf("%d\n", count_ones(0x68));
    printf("%d\n", count_ones(0));
    printf("%d\n", count_ones(UINT32_MAX));
    return 0;
}
