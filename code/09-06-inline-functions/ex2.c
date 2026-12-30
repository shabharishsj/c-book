#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* bit is always from 0 to 31 */

static inline uint32_t bit_set(uint32_t value, int bit)
{
    return value | UINT32_C(1) << bit;
}

static inline uint32_t bit_clear(uint32_t value, int bit)
{
    return value & ~(UINT32_C(1) << bit);
}

static inline uint32_t bit_toggle(uint32_t value, int bit)
{
    return value ^ UINT32_C(1) << bit;
}

static inline bool bit_test(uint32_t value, int bit)
{
    return (value >> bit & 1u) != 0;
}

int main(void)
{
    uint32_t v = 0;

    v = bit_set(v, 0);
    v = bit_set(v, 31);
    assert(v == 0x80000001u);
    assert(bit_test(v, 31) && !bit_test(v, 30));
    v = bit_clear(v, 0);
    v = bit_clear(v, 5);
    assert(v == 0x80000000u);
    v = bit_toggle(bit_toggle(v, 4), 31);
    assert(v == 0x10u);
    printf("All tests passed.\n");
    return 0;
}
