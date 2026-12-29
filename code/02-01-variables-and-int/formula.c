#include <stdio.h>

int main(void)
{
    int price = 5;
    int double_price = price + price;

    price = 8;

    printf("Twice the price: %d\n", double_price);
    return 0;
}
