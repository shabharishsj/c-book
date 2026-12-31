#include <stdio.h>

static long rounds_per_second(long clock, long prescaler, long reload)
{
    return clock / prescaler / (reload + 1);
}

int main(void)
{
    printf("%ld\n", rounds_per_second(16000000, 16, 999));
    printf("%ld\n", rounds_per_second(8000000, 8, 9999));
    printf("%ld\n", rounds_per_second(1000000, 1, 0));
    return 0;
}
