#include <stdio.h>

int price = 100;

int with_tax(int amount)
{
    price = amount * 120 / 100;
    return price;
}

int main(void)
{
    printf("%d\n", with_tax(50));
    printf("%d\n", price);
    return 0;
}
