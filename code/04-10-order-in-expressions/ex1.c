#include <stdio.h>

int main(void)
{
    int a = 2;
    int b = 3;
    int c = 4;

    printf("%d\n", (a + b) * c - 1);
    printf("%d\n", c - (b - a));
    printf("%d\n", a * b == 6 && !(c > 9));
    printf("%d\n", -a + b);
    printf("%d\n", c / b * b + c % b == c);
    printf("%d\n", a > b ? a : (b + 10));
    return 0;
}
