#include <assert.h>
#include <math.h>
#include <stdio.h>

double safe_divide(double a, double b, double otherwise)
{
    double quotient = a / b;

    return isfinite(quotient) ? quotient : otherwise;
}

int main(void)
{
    assert(safe_divide(10.0, 4.0, -1.0) == 2.5);
    assert(safe_divide(10.0, 0.0, -1.0) == -1.0);
    assert(safe_divide(0.0, 0.0, -1.0) == -1.0);
    assert(safe_divide(1e300, 1e-300, 0.0) == 0.0);
    assert(safe_divide(NAN, 2.0, 7.0) == 7.0);
    printf("All tests passed.\n");
    return 0;
}
