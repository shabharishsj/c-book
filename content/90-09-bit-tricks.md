# Bit tricks

Short expressions for single bits, masks and powers of two. Explained in [Bitwise basics](04-12-bitwise-basics.md), [Advanced bitwise work](13-06-advanced-bitwise-work.md) and [Registers and bit masks](16-03-registers-and-bit-masks.md). `x` is always an unsigned number with 32 bits (`uint32_t`), and `n` a number from 0 to 31. Widths are from 1 to 31.

::: tip Before you use one
Give it a name: a small `static inline` function, or a macro for constants. Nobody wants to decode `x & (x - 1)` in the middle of a program. And for the PC, the compiler often finds the trick by itself.
:::

## Single bits [Core]

| To do this | Write this |
|---|---|
| a mask with bit n | `1u << n` |
| set bit n | `x \|= 1u << n` |
| clear bit n | `x &= ~(1u << n)` |
| toggle bit n | `x ^= 1u << n` |
| test bit n | `(x >> n & 1u) != 0` |
| set bit n to the value b (0 or 1) | `x = (x & ~(1u << n)) \| (uint32_t)b << n` |

Always `1u`, and never `1`: `1 << 31` does not fit into an `int`.

## Groups of bits [Core]

| To do this | Write this |
|---|---|
| the lowest n bits as a mask (n < 32) | `(1u << n) - 1` |
| read `width` bits beginning at `place` | `x >> place & ((1u << width) - 1)` |
| replace them by v | `mask = ((1u << width) - 1) << place;` `x = (x & ~mask) \| (v << place & mask)` |
| all bits of mask set? | `(x & mask) == mask` |
| any of them set? | `(x & mask) != 0` |
| byte number i (0 is the lowest) | `(uint8_t)(x >> 8 * i)` |
| put four bytes together | `(uint32_t)b3 << 24 \| (uint32_t)b2 << 16 \| (uint32_t)b1 << 8 \| b0` |

## Powers of two [Core]

In this table, p is always a power of two: 1, 2, 4, 8 and so on.

| To do this | Write this |
|---|---|
| is x a power of two? | `x != 0 && (x & (x - 1)) == 0` |
| multiply by 2 to the n | `x << n` |
| divide by 2 to the n | `x >> n` (only for unsigned numbers) |
| remainder of the division by p | `x & (p - 1)` |
| round up to a multiple of p | `(x + p - 1) & ~(p - 1)` |
| round down to a multiple of p | `x & ~(p - 1)` |
| is an address aligned to p? | `((uintptr_t)a & (p - 1)) == 0` |
| next place in a ring of p places | `(i + 1) & (p - 1)` |

## Lowest and highest bit [Core]

| To do this | Write this |
|---|---|
| clear the lowest bit that is set | `x & (x - 1)` |
| only the lowest bit that is set | `x & -x`, clearer: `x & (~x + 1)` |
| fill everything below the highest set bit | `x \|= x >> 1; x \|= x >> 2; x \|= x >> 4; x \|= x >> 8; x \|= x >> 16;` |
| next power of two, at least x (x from 1 to 2³¹) | first `x--`, then fill as above, then `x++` |

## Counting and turning round [Core]

| To do this | Write this |
|---|---|
| how many bits are set? | `for (count = 0; x != 0; count++) x &= x - 1;` |
| rotate to the left by n | `x << n \| x >> (-n & 31u)` with an unsigned n |
| exchange the bytes (endianness) | `x >> 24 \| (x >> 8 & 0xFF00) \| (x << 8 & 0xFF0000) \| x << 24` |
| odd number of set bits (parity)? | `x ^= x >> 16; x ^= x >> 8; x ^= x >> 4; x ^= x >> 2; x ^= x >> 1; x & 1` |

With GCC, there are functions that often become a single instruction. In C23, similar ones are in `<stdbit.h>` ([C23 library](13-21-c23-library.md)):

| GCC | C23 | Result |
|---|---|---|
| `__builtin_popcount(x)` | `stdc_count_ones(x)` | set bits |
| `__builtin_clz(x)` | `stdc_leading_zeros(x)` | zeros at the top. GCC: undefined for 0 |
| `__builtin_ctz(x)` | `stdc_trailing_zeros(x)` | zeros at the bottom. GCC: undefined for 0 |
| `__builtin_bswap32(x)` | | bytes exchanged |

## Signs and comparisons [Deeper]

Here, a and b are `int`, and `now` and t are `uint32_t`.

| To do this | Write this | Better |
|---|---|---|
| do two numbers have different signs? | `(a ^ b) < 0` | `(a < 0) != (b < 0)` |
| exchange without a third variable | `a ^= b; b ^= a; a ^= b;` | with a third variable. This one makes 0 if both are the same place |
| make a capital letter small (ASCII, only if it is a letter) | `c \| 0x20` | `tolower` |
| is an overflowing clock past the moment t? | `(int32_t)(now - t) >= 0` | this is good, as long as the two are less than 2³¹ apart. The conversion is implementation-defined, and works with GCC and all usual compilers |

## The traps [Core]

| Wrong | Why | Right |
|---|---|---|
| `x & 1 == 0` | `==` comes first | `(x & 1) == 0` |
| `1 << 31` | does not fit into `int`: undefined | `1u << 31` |
| `1u << 32` | as many bits as the type has: undefined | a check before it, or `(uint64_t)1 << 32` |
| `~x >> 4` with `uint8_t x` | `~x` is an `int` with 32 bits, and negative | `(uint8_t)~x >> 4` |
| `b << 24` with `uint8_t b` | `b` becomes an `int`: can overflow | `(uint32_t)b << 24` |
| `n >> 1` with a negative n | implementation-defined | `n / 2` (rounds differently) |
| `REG \|= FLAG` to delete a flag | in some registers, writing a 1 deletes a flag. `\|=` reads all flags that are set, and writes them back as 1. So *all* of them are deleted | `REG = FLAG`. See [Register hazards](16-04-register-hazards.md) |

## All of them, tested [Core]

The tricks for bits, groups and powers of two are checked here against slow and simple versions, for thousands of numbers:

```c file=tricks.c std=gnu17 flags="-Wconversion -Wshadow"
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
```

```output for=tricks.c
5000 numbers, all tricks right
```
