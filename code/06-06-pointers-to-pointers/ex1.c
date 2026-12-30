#include <stdio.h>

int main(void)
{
    int a = 1;
    int b = 2;
    int *p = &a;
    int *q = &b;
    int **pp = &p;

    **pp = 10;
    *pp = &a;
    **pp = 20;
    pp = &q;
    *q = **pp + 1;
    printf("%d %d %d\n", a, b, *p);
    return 0;
}
