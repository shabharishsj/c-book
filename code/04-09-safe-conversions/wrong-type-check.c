#include <limits.h>
#include <stdio.h>

int main(void)
{
    double value = 2147483647.5;

    if (value + 1 <= INT_MAX) {
        printf("fits\n");
    } else {
        printf("does not fit\n");
    }

    float small = 2147483648.0F;
    if (small <= INT_MAX) {
        printf("fits: %f\n", small);
    }
    return 0;
}
