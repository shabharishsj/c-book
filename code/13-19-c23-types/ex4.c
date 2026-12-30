#include <stdio.h>

constexpr int BITS = 500;               /* 1000 to the power of 50 is below 2 to the power of 500 */
constexpr int DIGITS = 151;             /* a 1 and 150 zeros */

typedef unsigned _BitInt(BITS) big;

static void print_big(big number)
{
    char text[DIGITS + 1] = {};
    char *p = &text[DIGITS];

    do {
        *--p = (char)('0' + (int)(number % 10));
        number /= 10;
    } while (number > 0);
    printf("%s\n", p);
}

int main(void)
{
    int base = 0;
    int exponent = 0;

    if (scanf("%d %d", &base, &exponent) != 2
        || base < 0 || base > 1000 || exponent < 0 || exponent > 50) {
        printf("not possible\n");
        return 1;
    }

    big power = 1;

    for (int i = 0; i < exponent; i++) {
        power *= (big)base;
    }
    print_big(power);
    return 0;
}
