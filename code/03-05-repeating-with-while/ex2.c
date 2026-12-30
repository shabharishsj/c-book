#include <stdio.h>

int main(void)
{
    double money = 1000.0;
    int years = 0;

    while (money < 1500.0) {
        money *= 1.04;
        years++;
    }

    printf("%d years, %.2f\n", years, money);
    return 0;
}
