#include <stdio.h>

int main(void)
{
    int base = 0;
    int exponent = 0;
    int result = 1;

    printf("Base and exponent: ");
    if (scanf("%d %d", &base, &exponent) != 2 || exponent < 0) {
        return 1;
    }

    /* Invariant: result * (base to the power of exponent) never changes */
    while (exponent > 0) {
        printf("%d %d %d\n", base, exponent, result);
        if (exponent % 2 == 1) {
            result *= base;
        }
        exponent /= 2;
        if (exponent > 0) {
            base *= base;
        }
    }

    printf("%d\n", result);
    return 0;
}
