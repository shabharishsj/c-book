#include <stdio.h>

int main(void)
{
    int a = 0b1010;
    int b = 1'0;
    int c[4] = {};

    printf("%d %d %d\n", a, a + b, c[3]);
    return 0;
}
