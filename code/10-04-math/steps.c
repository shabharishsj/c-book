#include <math.h>
#include <stdio.h>

int main(void)
{
    double x = 21.374;

    printf("two digits   %.3f\n", round(x * 100.0) / 100.0);
    printf("half degrees %.3f\n", round(x / 0.5) * 0.5);

    long tenths = lround(x * 10.0);

    printf("in tenths    %ld\n", tenths);
    return 0;
}
