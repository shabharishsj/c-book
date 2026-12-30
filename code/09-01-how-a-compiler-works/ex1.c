#include <stdio.h>

int main(void)
{
    int a = 5;
    int b = 2;
    int c = a + ++b;
    int d = 10 - 4 - 3;

    printf("%d %d %d %d\n", a, b, c, d);
    return 0;
}
