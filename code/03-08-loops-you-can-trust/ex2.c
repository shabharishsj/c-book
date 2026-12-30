#include <stdio.h>

int main(void)
{
    int base = 0;
    int exponent = 0;

    printf("Base and exponent: ");
    if (scanf("%d %d", &base, &exponent) != 2 || exponent < 0) {
        return 1;
    }

    /* Invariant: before iteration i, result is base to the power of i */
    int result = 1;
    for (int i = 0; i < exponent; i++) {
        result *= base;
    }

    printf("%d\n", result);
    return 0;
}
