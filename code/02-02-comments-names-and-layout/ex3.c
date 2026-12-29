#include <stdio.h>

int main(void)
{
    int first_price = 5;
    int second_price = 7;
    int new_price = 3;
    int total = 0;        // start at zero

    total = first_price + second_price + new_price;
    printf("Total: %d\n", total);
    return 0;
}
