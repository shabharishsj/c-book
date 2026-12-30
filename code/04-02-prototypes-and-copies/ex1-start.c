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
    int c = change(b, a);

    printf("%d %d %d\n", a, b, c);
    return 0;
}
