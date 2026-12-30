#include <stdio.h>

int main(void)
{
    double price = 19.99;

    int price_cents = (int)(price * 100 + 0.5);
    int paid_cents = 50 * 100;
    int change_cents = paid_cents - price_cents;

    printf("Change: %d.%02d\n", change_cents / 100, change_cents % 100);
    return 0;
}
