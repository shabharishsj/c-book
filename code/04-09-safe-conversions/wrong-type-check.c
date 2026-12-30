#include <limits.h>
#include <stdio.h>

int main(void)
{
    float small = 2147483648.0F;
    if (small <= INT_MAX) {
        printf("fits: %f\n", small);
    }
    return 0;
}
