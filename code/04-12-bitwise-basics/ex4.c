#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int count_ones(uint32_t x)
{
    int ones = 0;

    while (x != 0) {
        ones += (int)(x & 1U);
        x >>= 1;
    }
    return ones;
}

int main(void)
{
    int number = 0;

    assert(count_ones(0) == 0);
    assert(count_ones(1) == 1);
    assert(count_ones(0x80000000) == 1);
    assert(count_ones(0xFFFFFFFF) == 32);
    assert(count_ones(0x5A) == 4);

    printf("Number: ");
    if (scanf("%d", &number) != 1 || number < 0) {
        return 1;
    }
    printf("ones: %d\n", count_ones((uint32_t)number));
    return 0;
}
