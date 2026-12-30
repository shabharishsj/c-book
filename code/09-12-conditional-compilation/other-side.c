#include <stdio.h>

#define USE_METRIC 1

int main(void)
{
    double km = 10.0;

#if USE_METRIC
    printf("%.1f km\n", km);
#else
    printf("%.1f miles\n", kilometres * 0.621);
#endif
    return 0;
}
