#include <stdio.h>

#include "stats.h"

int main(void)
{
    const double values[] = {1.0, 2.0, 6.0};

    printf("average %.1f\n", stats_average(values, 3));
    return 0;
}
