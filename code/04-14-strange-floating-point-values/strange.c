#include <stdio.h>

int main(void)
{
    double zero = 0.0;
    double x = 1.0 / zero;
    double y = zero / zero;

    printf("%f\n", x);
    printf("%d\n", x > 1e300);
    printf("%d\n", y == y);
    return 0;
}
