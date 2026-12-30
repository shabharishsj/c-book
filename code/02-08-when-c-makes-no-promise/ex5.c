#include <stdio.h>

int main(void)
{
    int low = 2000000000;
    int high = 2100000000;

    int middle = low + (high - low) / 2;

    printf("middle: %d\n", middle);
    return 0;
}
