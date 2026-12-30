#include <stdio.h>

int main(void)
{
    int a = 1;
    int b = 2;
    int *p = &a;
    int *q = &b;

    *p = *q + 10;
    *q = *p;
    *q = *q + 1;
    printf("%d %d\n", a, b);
    printf("%d\n", p == q);
    return 0;
}
