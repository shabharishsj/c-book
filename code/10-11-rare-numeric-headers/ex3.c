#include <fenv.h>
#include <stdio.h>

static double sum_of_tenths(int mode)
{
    int old = fegetround();
    volatile double tenth = 0.1;
    volatile double total = 0.0;

    fesetround(mode);
    for (int i = 0; i < 10; i++) {
        total += tenth;
    }
    fesetround(old);
    return total;
}

int main(void)
{
    double low = sum_of_tenths(FE_DOWNWARD);
    double high = sum_of_tenths(FE_UPWARD);

    printf("low is below 1: %s\n", low < 1.0 ? "yes" : "no");
    printf("high is above 1: %s\n", high > 1.0 ? "yes" : "no");
    printf("0.35 as usual: %.1f\n", 0.35);
    return 0;
}
