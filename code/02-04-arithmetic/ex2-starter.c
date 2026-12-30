#include <stdio.h>

int main(void)
{
    int amount = 186;

    printf("50: %d\n", amount / 50);
    amount %= 50;

    printf("20: %d\n", amount / 20);
    amount %= 20;

    return 0;
}
