#include <stdio.h>

void swap(int x, int y)
{
    int temp = x;
    x = y;
    y = temp;
    printf("in swap: x = %d, y = %d\n", x, y);
}

int main(void)
{
    int a = 3;
    int b = 5;

    printf("before:  a = %d, b = %d\n", a, b);
    swap(a, b);
    printf("after:   a = %d, b = %d\n", a, b);
    return 0;
}
