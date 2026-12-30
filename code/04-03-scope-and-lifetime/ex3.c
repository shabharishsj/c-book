#include <stdio.h>

int add(int total, int amount)
{
    return total + amount;
}

int main(void)
{
    int total = 0;

    for (int i = 1; i <= 3; i++) {
        int price = i * 10;
        total = add(total, price);
    }
    printf("total: %d\n", total);
    return 0;
}
