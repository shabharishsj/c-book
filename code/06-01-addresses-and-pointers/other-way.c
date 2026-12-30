#include <stdio.h>

int main(void)
{
    int apples = 3;
    int *place = &apples;

    *place = 10;
    *place = *place + 1;

    printf("%d\n", apples);
    return 0;
}
