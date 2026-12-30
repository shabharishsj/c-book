#include <stdio.h>
#include <tgmath.h>

int main(void)
{
    float f = 2.0f;
    double d = 2.0;
    double complex z = -2.0;

    printf("float   %.10f, %zu bytes\n", (double)sqrt(f), sizeof sqrt(f));
    printf("double  %.10f, %zu bytes\n", sqrt(d), sizeof sqrt(d));
    printf("complex %.10f i, %zu bytes\n", cimag(sqrt(z)), sizeof sqrt(z));
    return 0;
}
