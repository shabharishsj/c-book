#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

uint32_t set_bit(uint32_t x, unsigned int bit)
{
    return x | ((uint32_t)1 << bit);
}

uint32_t clear_bit(uint32_t x, unsigned int bit)
{
    return x & ~((uint32_t)1 << bit);
}

uint32_t flip_bit(uint32_t x, unsigned int bit)
{
    return x ^ ((uint32_t)1 << bit);
}

bool has_bit(uint32_t x, unsigned int bit)
{
    return (x & ((uint32_t)1 << bit)) != 0;
}

int main(void)
{
    assert(set_bit(0x00, 3) == 0x08);
    assert(set_bit(0x08, 3) == 0x08);
    assert(set_bit(0x01, 31) == 0x80000001);
    assert(clear_bit(0xFF, 0) == 0xFE);
    assert(clear_bit(0xFE, 0) == 0xFE);
    assert(flip_bit(0x0F, 3) == 0x07);
    assert(flip_bit(0x07, 3) == 0x0F);
    assert(has_bit(0x80000000, 31));
    assert(!has_bit(0x7FFFFFFF, 31));
    printf("All tests passed.\n");
    return 0;
}
