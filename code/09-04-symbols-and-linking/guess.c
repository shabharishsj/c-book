#include <stdio.h>

int main(void)
{
    double r = cube(2.0);

    printf("%f\n", r);
    return 0;
}

double cube(double x)
{
    return x * x * x;
}
