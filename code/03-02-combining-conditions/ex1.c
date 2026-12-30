#include <stdio.h>

int main(void)
{
    int a = 5;
    int b = 7;

    printf("%d\n", a > 3 && b > 3);
    printf("%d\n", a > 3 || b > 3);
    printf("%d\n", !(a > 3));
    printf("%d\n", b != 0 && a / b > 1);
    printf("%d\n", a > b ? a - b : b - a);
    printf("%d\n", (a == 5 && b == 5) || a > b);
    return 0;
}
