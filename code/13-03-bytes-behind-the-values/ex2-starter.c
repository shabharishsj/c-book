#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(float) == sizeof(uint32_t), "float must have 32 bits");

static bool has_minus(float f)
{
    /* your code here */
    return false;
}

static bool same_bits(float a, float b)
{
    /* your code here */
    return false;
}

int main(void)
{
    printf("%d %d %d\n", has_minus(1.5f), has_minus(-1.5f), has_minus(-0.0f));
    printf("zeros:  equal %d, same bits %d\n", 0.0f == -0.0f, same_bits(0.0f, -0.0f));
    printf("NaN:    equal %d, same bits %d\n", NAN == NAN, same_bits(NAN, NAN));
    return 0;
}
