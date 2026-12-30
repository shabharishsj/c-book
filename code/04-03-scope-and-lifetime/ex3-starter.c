#include <stdio.h>

int total;

void add(int amount)
{
    int total = 0;
    total += amount;
}

int main(void)
{
    for (int i = 1; i <= 3; i++) {
        int price = i * 10;
    }
    add(price);
    printf("total: %d\n", total);
    return 0;
}
