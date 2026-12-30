#include <stdio.h>

void swap(int *x, int *y)
{
    *x = *x ^ *y;
    *y = *x ^ *y;
    *x = *x ^ *y;
}

int main(void)
{
    int a = 3;
    int b = 5;

    swap(&a, &b);
    printf("a = %d, b = %d\n", a, b);
    swap(&a, &a);
    printf("a = %d\n", a);
    return 0;
}
