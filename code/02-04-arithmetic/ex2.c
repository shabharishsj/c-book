#include <stdio.h>

int main(void)
{
    int amount = 186;

    printf("50: %d\n", amount / 50);
    amount %= 50;

    printf("20: %d\n", amount / 20);
    amount %= 20;

    printf("5: %d\n", amount / 5);
    amount %= 5;

    printf("1: %d\n", amount);
    return 0;
}
