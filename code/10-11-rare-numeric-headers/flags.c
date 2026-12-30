#include <fenv.h>
#include <stdio.h>

static void divide(double a, double b)
{
    volatile double x = a;              /* volatile: really calculate it now */
    volatile double y = b;

    feclearexcept(FE_ALL_EXCEPT);

    volatile double result = x / y;
    int found = fetestexcept(FE_ALL_EXCEPT);

    printf("%6g / %-6g = %-8g%s%s%s%s\n", a, b, result,
           found & FE_DIVBYZERO ? " by zero" : "",
           found & FE_INVALID ? " invalid" : "",
           found & FE_OVERFLOW ? " overflow" : "",
           found & FE_INEXACT ? " inexact" : "");
}

int main(void)
{
    divide(1.0, 4.0);
    divide(1.0, 3.0);
    divide(1.0, 0.0);
    divide(0.0, 0.0);
    divide(1e300, 1e-300);
    return 0;
}
