#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(float) == sizeof(uint32_t), "float must have 32 bits");

static uint32_t bits_of(float f)
{
    uint32_t u = 0;

    memcpy(&u, &f, sizeof u);
    return u;
}

static bool has_minus(float f)
{
    return bits_of(f) >> 31 == 1;
}

static bool same_bits(float a, float b)
{
    return bits_of(a) == bits_of(b);
}

int main(void)
{
    printf("%d %d %d\n", has_minus(1.5f), has_minus(-1.5f), has_minus(-0.0f));
    printf("zeros:  equal %d, same bits %d\n", 0.0f == -0.0f, same_bits(0.0f, -0.0f));
    printf("NaN:    equal %d, same bits %d\n", NAN == NAN, same_bits(NAN, NAN));
    return 0;
}
