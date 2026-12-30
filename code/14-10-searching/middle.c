#include <stdio.h>

int main(void)
{
    int low = 1400000000;
    int high = 1500000000;

    printf("%d\n", low + (high - low) / 2);
    printf("%d\n", (low + high) / 2);       /* BROKEN - do not copy */
    return 0;
}
