#include <complex.h>
#include <stdio.h>

int main(void)
{
    double complex z = 2.0 + 1.0 * I;

    for (int i = 0; i < 4; i++) {
        z = z * I;
        printf("%.0f %.0f\n", creal(z), cimag(z));
    }
    return 0;
}
