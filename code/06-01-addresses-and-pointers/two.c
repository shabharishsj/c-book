#include <stdio.h>

int main(void)
{
    int a = 1;
    int *p, q;

    p = &a;
    q = &a;
    printf("%d %d\n", *p, q);
    return 0;
}
