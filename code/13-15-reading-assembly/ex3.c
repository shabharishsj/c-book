#include <stdint.h>
#include <stdio.h>

/* x / 10, without a division */
static uint32_t tenth(uint32_t x)
{
    return (uint32_t)((uint64_t)x * 3435973837U >> 35);
}

int main(void)
{
    int count = 0;

    for (uint32_t x = 1; x <= 40; x++) {
        if (tenth(x) * 10 == x) {
            count++;
        }
    }
    printf("%d\n", count);
    return 0;
}
