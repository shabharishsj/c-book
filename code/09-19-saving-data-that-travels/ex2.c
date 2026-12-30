#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(double) == 8, "double must have 64 bits");

/* The highest byte first. */
static void put_be64(uint8_t *out, uint64_t value)
{
    for (int i = 0; i < 8; i++) {
        out[i] = (uint8_t)(value >> (56 - 8 * i) & 0xff);
    }
}

static uint64_t get_be64(const uint8_t *in)
{
    uint64_t value = 0;

    for (int i = 0; i < 8; i++) {
        value = value << 8 | in[i];
    }
    return value;
}

static void put_double(uint8_t *out, double value)
{
    uint64_t bits = 0;

    memcpy(&bits, &value, sizeof bits);
    put_be64(out, bits);
}

static double get_double(const uint8_t *in)
{
    uint64_t bits = get_be64(in);
    double value = 0.0;

    memcpy(&value, &bits, sizeof value);
    return value;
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
