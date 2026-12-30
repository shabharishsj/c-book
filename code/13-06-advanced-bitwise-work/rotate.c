#include <stdint.h>
#include <stdio.h>

static uint32_t rotate_left(uint32_t x, unsigned int n)
{
    n &= 31;                            /* 32 places are a full turn */
    return x << n | x >> (-n & 31);
}

int main(void)
{
    printf("%08x\n", (unsigned int)rotate_left(0x12345678, 8));
    printf("%08x\n", (unsigned int)rotate_left(0x12345678, 0));
    printf("%08x\n", (unsigned int)rotate_left(0x80000001, 1));
    return 0;
}
