#include <stdint.h>
#include <stdio.h>

typedef int16_t q8;

static q8 saturate(int32_t n)
{
    return (q8)(n > INT16_MAX ? INT16_MAX : n < INT16_MIN ? INT16_MIN : n);
}

/* Rounded to the nearest number, a half away from zero. d is not 0. */
static int32_t divide(int32_t n, int32_t d)
{
    int32_t positive_n = n < 0 ? -n : n;
    int32_t positive_d = d < 0 ? -d : d;
    int32_t result = (positive_n + positive_d / 2) / positive_d;

    return (n < 0) != (d < 0) ? -result : result;
}

static q8 q8_mul(q8 a, q8 b)
{
    return saturate(divide((int32_t)a * b, 256));
}

static q8 q8_div(q8 a, q8 b)
{
    if (b == 0) {
        return a < 0 ? INT16_MIN : INT16_MAX;
    }
    return saturate(divide((int32_t)a * 256, b));
}

int main(void)
{
    printf("%d %d %d\n", q8_mul(384, 576), q8_mul(-384, 1), q8_mul(25600, 512));
    printf("%d %d %d\n", q8_div(256, 768), q8_div(-25600, 64), q8_div(-1, 0));
    return 0;
}
