#include <assert.h>
#include <float.h>
#include <stdio.h>

double gap(double x)
{
    double step = 1.0;

    assert(x > 0.0);
    while (step < x) {
        step *= 2.0;
    }
    while (x + step / 2.0 > x) {
        step /= 2.0;
    }
    return step;
}

int main(void)
{
    assert(gap(1.0) == DBL_EPSILON);

    printf("at 1: %g\n", gap(1.0));
    printf("at 1000: %g\n", gap(1000.0));
    printf("at 1e+15: %g\n", gap(1e15));
    printf("at 1e+16: %g\n", gap(1e16));
    return 0;
}
