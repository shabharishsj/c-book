#include <stdio.h>

enum { REGISTERS = 16 };                /* words */

static int size_of_stack(const int frames[], int count)
{
    int sum = 0;

    for (int i = 0; i < count; i++) {
        sum += frames[i];
    }
    sum = (sum + 3) / 4 + REGISTERS;            /* now in words */
    sum = (sum * 5 + 3) / 4;                    /* a quarter more, rounded up */
    return (sum + 7) / 8 * 8;
}

int main(void)
{
    const int chain[] = {8, 48, 88, 32};
    const int tiny[] = {8};

    printf("%d words\n", size_of_stack(chain, 4));
    printf("%d words\n", size_of_stack(tiny, 1));
    return 0;
}
