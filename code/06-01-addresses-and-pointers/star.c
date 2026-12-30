#include <stdio.h>

int main(void)
{
    int n = 5;
    int *p;

    *p = &n;
    p = 7;
    printf("%d\n", *p);
    return 0;
}
