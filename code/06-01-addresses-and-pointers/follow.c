#include <stdio.h>

int main(void)
{
    int a = 5;
    int b = 7;
    int *p = &a;

    printf("%d\n", *p);
    *p = 6;
    p = &b;
    *p = 8;
    printf("%d %d\n", a, b);
    return 0;
}
