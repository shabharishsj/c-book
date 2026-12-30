#include <stdio.h>

int main(void)
{
    int n = 5;
    int *p = &n;
    int **pp = &p;

    printf("%d %d %d\n", n, *p, **pp);
    **pp = 6;
    printf("%d\n", n);
    return 0;
}
