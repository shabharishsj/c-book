#include <stdio.h>

int main(void)
{
    int a = 10;
    int b = 10;

    printf("%d\n", a > b);
    printf("%d\n", a / b == 3);
    printf("%d\n", a % b != 1);
    printf("%d\n", a - 7 <= b);
    printf("%d\n", 'a' < 'b');
    printf("%d\n", a == b);
    return 0;
}
