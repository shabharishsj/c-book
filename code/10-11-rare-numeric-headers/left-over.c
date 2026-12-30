#include <fenv.h>
#include <stdio.h>

static double careful_sum(const double *list, int count)
{
    volatile double total = 0.0;

    fesetround(FE_UPWARD);
    for (int i = 0; i < count; i++) {
        total += list[i];
    }
    return total;
}

int main(void)
{
    const double prices[] = {0.1, 0.2, 0.3};

    printf("%.1f\n", 2.01);
    printf("%.1f\n", careful_sum(prices, 3));
    printf("%.1f\n", 2.01);
    return 0;
}
