#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* width ones on the right. width: 1 to 32 */
static uint32_t ones(unsigned int width)
{
    assert(width >= 1 && width <= 32);
    return UINT32_MAX >> (32 - width);
}

static uint32_t field_get(uint32_t word, unsigned int position, unsigned int width)
{
    return word >> position & ones(width);
}

/* Changes only this field. Bits of value that do not fit are cut off. */
static uint32_t field_set(uint32_t word, unsigned int position, unsigned int width,
                          uint32_t value)
{
    uint32_t mask = ones(width) << position;

    return (word & ~mask) | (value << position & mask);
}

int main(void)
{
    uint32_t date = 0;

    date = field_set(date, 9, 7, 2027 - 1980);
    date = field_set(date, 5, 4, 1);
    date = field_set(date, 0, 5, 15);
    printf("packed %04x\n", (unsigned int)date);
    date = field_set(date, 5, 4, 12);           /* January becomes December */
    printf("%u-%02u-%02u\n", 1980 + (unsigned int)field_get(date, 9, 7),
           (unsigned int)field_get(date, 5, 4), (unsigned int)field_get(date, 0, 5));
    return 0;
}
