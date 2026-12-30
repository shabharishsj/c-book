#include <stdio.h>

int change(int a, int b)
{
    a = a + b;
    b = 0;
    return a;
}

int main(void)
{
    int a = 5;
    int b = 7;

    a = change(b, a);

    printf("%d %d\n", a, b);
    return 0;
}
