#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static bool bit(uint32_t x, unsigned int n)             /* slow, but obviously right */
{
    for (; n > 0; n--) {
        x /= 2;
    }
    return x % 2 == 1;
}

static uint32_t power(unsigned int n)
{
    uint32_t p = 1;

    for (; n > 0; n--) {
        p *= 2;
    }
    return p;
}

static uint32_t next_power(uint32_t x)
{
    x--;
    x |= x >> 1;
    x |= x >> 2;
    x |= x >> 4;
    x |= x >> 8;
    x |= x >> 16;
    return x + 1;
}

static uint32_t rotate(uint32_t x, unsigned int n)
{
    return x << n | x >> (-n & 31u);
}

static bool parity(uint32_t x)
{
    x ^= x >> 16;
    x ^= x >> 8;
    x ^= x >> 4;
    x ^= x >> 2;
    x ^= x >> 1;
    return (x & 1) != 0;
}

static void check_bits(uint32_t x)
{
    unsigned int ones = 0;
    unsigned int lowest = 32;

    for (unsigned int n = 0; n < 32; n++) {
        uint32_t cleared = x & ~(1u << n);

        assert(((x >> n & 1u) != 0) == bit(x, n));
        assert(1u << n == power(n));
        assert((x | 1u << n) - cleared == power(n) && !bit(cleared, n));
        assert((x ^ 1u << n) == (bit(x, n) ? cleared : (x | 1u << n)));
        assert((cleared | (uint32_t)0 << n) == cleared);
        assert((cleared | (uint32_t)1 << n) == (x | 1u << n));
        assert(x << n == x * power(n));
        assert((x & ((1u << n) - 1)) == x % power(n) && x >> n == x / power(n));
        assert(bit(rotate(x, n), n) == bit(x, 0));
        ones += bit(x, n);
        if (bit(x, n) && lowest == 32) {
            lowest = n;
        }
    }

    uint32_t rest = x;
    unsigned int count = 0;

    for (count = 0; rest != 0; count++) {
        rest &= rest - 1;
    }
    assert(count == ones && parity(x) == (ones % 2 == 1));
    assert((x != 0 && (x & (x - 1)) == 0) == (ones == 1));
    if (x != 0) {
        assert((x & (~x + 1)) == power(lowest) && (x & -x) == power(lowest));
        assert((x & (x - 1)) == x - power(lowest));
        assert((unsigned int)__builtin_ctz(x) == lowest);
        assert(bit(x, 31u - (unsigned int)__builtin_clz(x)));
        assert(x >> (31 - __builtin_clz(x)) == 1);
    }
    assert((unsigned int)__builtin_popcount(x) == ones);
}

static void check_bytes(uint32_t x)
{
    uint8_t b0 = (uint8_t)x;
    uint8_t b1 = (uint8_t)(x >> 8 * 1);
    uint8_t b2 = (uint8_t)(x >> 8 * 2);
    uint8_t b3 = (uint8_t)(x >> 8 * 3);
    uint32_t turned = x >> 24 | (x >> 8 & 0xFF00) | (x << 8 & 0xFF0000) | x << 24;

    assert(((uint32_t)b3 << 24 | (uint32_t)b2 << 16 | (uint32_t)b1 << 8 | b0) == x);
    assert(turned == __builtin_bswap32(x));
}

static void check_groups(uint32_t x)
{
    for (unsigned int width = 1; width < 32; width++) {
        for (unsigned int place = 0; place + width <= 32; place += 3) {
            uint32_t v = 0x5A5A5A5Au % power(width);
            uint32_t mask = ((1u << width) - 1) << place;
            uint32_t changed = (x & ~mask) | (v << place & mask);

            assert((changed >> place & ((1u << width) - 1)) == v);
            assert((changed & ~mask) == (x & ~mask));
            assert((x >> place & ((1u << width) - 1)) == x / power(place) % power(width));
            assert(((x & mask) != 0) == (x / power(place) % power(width) != 0));
            assert(((x & mask) == mask) == (x / power(place) % power(width) == power(width) - 1));
        }
    }
    for (uint32_t p = 1; p <= 1024; p *= 2) {
        uint32_t small = x % 1000000;

        assert(((small + p - 1) & ~(p - 1)) == (small + p - 1) / p * p);
        assert((small & ~(p - 1)) == small / p * p);
        assert(((small + 1) & (p - 1)) == (small + 1) % p);
    }
}

int main(void)
{
    uint32_t x = 0;
    int numbers = 0;

    for (int i = 0; i < 5000; i++) {
        check_bits(x);
        check_bytes(x);
        check_groups(x);
        x = i < 1000 ? x + 1 : x * 1664525u + 1013904223u;      /* first small, then mixed */
        numbers++;
    }
    for (uint32_t n = 1; n < 5000; n++) {
        uint32_t p = 1;

        while (p < n) {
            p *= 2;
        }
        assert(next_power(n) == p);
    }
    for (int a = -50; a <= 50; a++) {
        for (int b = -50; b <= 50; b++) {
            assert(((a ^ b) < 0) == ((a < 0) != (b < 0)));
        }
    }
    assert(((uintptr_t)&x & (sizeof x - 1)) == 0);              /* it is aligned */
    assert((int32_t)(5u - 0xFFFFFFF0u) >= 0 && (int32_t)(0xFFFFFFF0u - 5u) < 0);
    printf("%d numbers, all tricks right\n", numbers);
    return 0;
}
