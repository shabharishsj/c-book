#include <math.h>
#include <stdio.h>

int main(void)
{
    double x = NAN;
    double y = INFINITY;

    printf("%d\n", x == x);
    printf("%d\n", y == y);
    printf("%d\n", y > 1e308);
    printf("%d\n", x > y || x < y);
    printf("%d\n", isfinite(x + y) != 0);
    return 0;
}
