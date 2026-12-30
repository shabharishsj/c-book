#include <stdio.h>

int main(void)
{
    int number = 2047;
    int digits = 0;

    do {
        number /= 10;
        digits++;
    } while (number != 0);

    printf("%d digits\n", digits);
    return 0;
}
