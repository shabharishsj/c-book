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

void show(double x)
{
    printf("at %g: %g\n", x, gap(x));
}

int main(void)
{
    assert(gap(1.0) == DBL_EPSILON);

    show(1.0);
    show(1000.0);
    show(1e15);
    show(1e16);
    return 0;
}
