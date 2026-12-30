#include <stdio.h>

int main(void)
{
    int i = 3;

    int sum = i + (i + 1);
    i += 2;
    printf("sum: %d\n", sum);

    i++;
    printf("next: %d\n", i);

    printf("pair: %d %d\n", i, i + 1);
    return 0;
}
