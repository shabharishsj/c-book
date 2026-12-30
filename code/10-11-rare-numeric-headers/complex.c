#include <complex.h>
#include <stdio.h>

static void show(const char *label, double complex z)
{
    printf("%-9s %5.1f %+5.1fi\n", label, creal(z), cimag(z));
}

int main(void)
{
    double complex a = 3.0 + 4.0 * I;
    double complex b = 1.0 - 2.0 * I;

    show("a", a);
    show("a + b", a + b);
    show("a * b", a * b);
    show("a * i", a * I);
    show("root(-1)", csqrt(-1.0));
    printf("distance of a from 0: %.1f\n", cabs(a));
    return 0;
}
