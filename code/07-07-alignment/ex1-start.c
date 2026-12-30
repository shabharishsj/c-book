#include <stdio.h>

int main(void)
{
    const unsigned int addresses[] = {1000, 1002, 1004, 1008};

    for (int i = 0; i < 4; i++) {
        printf("%u: int %d, double %d\n", addresses[i],
               addresses[i] % 4 == 0, addresses[i] % 8 == 0);
    }
    return 0;
}
