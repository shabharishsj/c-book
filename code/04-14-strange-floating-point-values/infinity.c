#include <math.h>
#include <stdio.h>

int main(void)
{
    double inf = INFINITY;

    printf("%f\n", inf + 1.0);
    printf("%f\n", inf * -2.0);
    printf("%f\n", 100.0 / inf);
    printf("%d\n", inf > 1e308);
    printf("%d\n", inf == inf);
    return 0;
}
