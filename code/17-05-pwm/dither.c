#include <stdio.h>

int main(void)
{
    const int wished = 725;                     /* 7.25 beats, in hundredths */
    int rest = 0;
    int total = 0;

    for (int round = 0; round < 8; round++) {
        int compare = (wished + rest) / 100;

        rest = (wished + rest) % 100;
        total += compare;
        printf("%d ", compare);
    }
    printf(" average %.2f\n", total / 8.0);
    return 0;
}
