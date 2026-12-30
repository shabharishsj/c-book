#include <stdio.h>

int remainder_of(int number, int divisor)
{
    return divisor % number;
}

int main(void)
{
    for (int i = 0; i < 5; i++) {
        printf("60 %% %d = %d\n", i, remainder_of(i, 60));
    }
    return 0;
}
