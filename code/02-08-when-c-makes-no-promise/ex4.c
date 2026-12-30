#include <stdio.h>

int main(void)
{
    int largest = 2147483647;
    int ms_per_day = 86400000;

    printf("full days: %d\n", largest / ms_per_day);
    printf("left over: %d ms\n", largest % ms_per_day);
    return 0;
}
