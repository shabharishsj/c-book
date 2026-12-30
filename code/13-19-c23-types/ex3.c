#include <stdio.h>

int main(void)
{
    constexpr int COUNT = 4;
    unsigned _BitInt(10) readings[COUNT] = {1000, 1010, 990, 1000};
    unsigned int sum = 0;

    for (int i = 0; i < COUNT; i++) {
        sum += readings[i];
    }
    printf("%u\n", sum / COUNT);
    return 0;
}
