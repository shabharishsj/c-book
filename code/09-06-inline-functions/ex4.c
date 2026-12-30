#include <assert.h>
#include <stdint.h>
#include <stdio.h>

enum { FIXED_ONE = 256 };

typedef struct {
    int32_t raw;                /* the value times 256 */
} Fixed;

static inline Fixed fixed_from_int(int n)
{
    return (Fixed){n * FIXED_ONE};
}

static inline Fixed fixed_from_ratio(int a, int b)
{
    return (Fixed){a * FIXED_ONE / b};
}

static inline Fixed fixed_add(Fixed a, Fixed b)
{
    return (Fixed){a.raw + b.raw};
}

static inline Fixed fixed_mul(Fixed a, Fixed b)
{
    return (Fixed){(int32_t)((int64_t)a.raw * b.raw / FIXED_ONE)};
}

static inline double fixed_to_double(Fixed f)
{
    return (double)f.raw / FIXED_ONE;
}

int main(void)
{
    Fixed product = fixed_mul(fixed_from_ratio(5, 2), fixed_from_int(4));
    Fixed result = fixed_add(product, fixed_from_ratio(1, 3));

    assert(product.raw == 10 * FIXED_ONE);
    printf("%.4f (%d)\n", fixed_to_double(result), (int)result.raw);
    return 0;
}
