#include <complex.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    double complex z = 3.0 + 4.0 * I;

    printf("%.1f\n", fabs(z));
    return 0;
}
