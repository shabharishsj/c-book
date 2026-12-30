#include <fenv.h>
#include <math.h>
#include <stdio.h>

static double third(int mode)
{
    int old = fegetround();
    volatile double one = 1.0;
    volatile double three = 3.0;

    fesetround(mode);

    volatile double result = one / three;

    fesetround(old);                    /* put the furniture back */
    return result;
}

int main(void)
{
    double low = third(FE_DOWNWARD);
    double high = third(FE_UPWARD);

    printf("down %.20f\n", low);
    printf("up   %.20f\n", high);
    printf("neighbours: %s\n", nextafter(low, 1.0) == high ? "yes" : "no");
    return 0;
}
