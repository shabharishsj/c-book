#include <stdio.h>

int main(void)
{
    int balance = -20;
    unsigned int minimum = 0;
    int price = 1500000;
    int pieces = 2000;

    printf("still in credit: %d\n", balance >= minimum);

    int total = (long long)price * pieces;
    printf("total: %d\n", total);

    double average = (double)(5 / 2);
    printf("average: %.1f\n", average);
    return 0;
}
