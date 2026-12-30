#include <stdio.h>

int main(void)
{
    float balance = 1000000.0F;

    balance += 0.03F;
    printf("%.2f\n", balance);
    return 0;
}
