#include <stdio.h>

int remainder_of(int number, int divisor)
{
    return number % divisor;
}

int main(void)
{
    for (int i = 1; i <= 5; i++) {
        printf("60 %% %d = %d\n", i, remainder_of(60, i));
    }
    return 0;
}
