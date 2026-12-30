#include <math.h>
#include <stdio.h>

int main(void)
{
    double x = NAN;

    printf("%d %d %d\n", x < 1.0, x >= 1.0, x == x);
    printf("%d\n", x != x);
    printf("%d\n", isnan(x + 100.0) != 0);
    return 0;
}
