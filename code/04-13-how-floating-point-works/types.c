#include <stdio.h>

int main(void)
{
    float f = 1.0F / 3.0F;
    double d = 1.0 / 3.0;
    long double l = 1.0L / 3.0L;

    printf("float       %2zu bytes: %.20f\n", sizeof f, f);
    printf("double      %2zu bytes: %.20f\n", sizeof d, d);
    printf("long double %2zu bytes: %.20Lf\n", sizeof l, l);
    return 0;
}
