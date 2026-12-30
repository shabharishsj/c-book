#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define ABS(x) _Generic((x),   \
        int: abs,              \
        long: labs,            \
        float: fabsf,          \
        default: fabs)(x)

int main(void)
{
    printf("%d %ld %.1f\n", ABS(-3), ABS(-4L), ABS(-2.5));
    return 0;
}
