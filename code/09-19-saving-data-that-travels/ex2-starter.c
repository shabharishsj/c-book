#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* The highest byte first. */
static void put_be64(uint8_t *out, uint64_t value)
{
    /* your code here: with a loop */
}

static uint64_t get_be64(const uint8_t *in)
{
    /* your code here */
}

static void put_double(uint8_t *out, double value)
{
    /* your code here: the bits of the double, as a uint64_t */
}

static double get_double(const uint8_t *in)
{
    /* your code here */
}

int main(void)
{
    const uint8_t expected[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const uint8_t one[8] = {0x3f, 0xf0, 0, 0, 0, 0, 0, 0};
    uint8_t b[8] = {0};

    put_be64(b, 0x0102030405060708u);
    assert(memcmp(b, expected, 8) == 0);
    assert(get_be64(b) == 0x0102030405060708u);
    put_be64(b, (uint64_t)-2);
    assert((int64_t)get_be64(b) == -2);
    put_double(b, 1.0);
    assert(memcmp(b, one, 8) == 0);
    put_double(b, -0.1);
    assert(!(get_double(b) < -0.1) && !(get_double(b) > -0.1));
    printf("All tests passed.\n");
    return 0;
}
