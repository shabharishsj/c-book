#include <stdio.h>

int main(void)
{
    int i = 3;

    int sum = i++ + i++;
    printf("sum: %d\n", sum);

    i = i++ + 1;
    printf("next: %d\n", i);

    printf("pair: %d %d\n", i, i++);
    return 0;
}
