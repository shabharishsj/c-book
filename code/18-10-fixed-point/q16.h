#ifndef Q16_H
#define Q16_H

#include <stdint.h>

/* Q16.16: the raw value is the number times 65536. */
typedef int32_t q16;

enum { Q16_ONE = 65536 };

/* For constants: Q16(1.5). The compiler calculates it, not the chip. */
#define Q16(x) ((q16)((x) * 65536.0 + ((x) >= 0 ? 0.5 : -0.5)))

static inline q16 q16_from_int(int n)
{
    return (q16)(n * Q16_ONE);
}

/* Rounded to the nearest whole number. */
static inline int q16_to_int(q16 a)
{
    return (int)(((int64_t)a + (a >= 0 ? Q16_ONE / 2 : -Q16_ONE / 2)) / Q16_ONE);
}

/* The result must fit into the range. Nobody checks this here. */
static inline q16 q16_mul(q16 a, q16 b)
{
    int64_t product = (int64_t)a * b;           /* up to 64 bits */

    return (q16)((product + (product >= 0 ? Q16_ONE / 2 : -Q16_ONE / 2)) / Q16_ONE);
}

/* b must not be 0. */
static inline q16 q16_div(q16 a, q16 b)
{
    return (q16)((int64_t)a * Q16_ONE / b);
}

#endif
