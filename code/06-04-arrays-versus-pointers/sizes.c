#include <stdio.h>

int main(void)
{
    int a[5] = {1, 2, 3, 4, 5};
    int *p = a;

    printf("a: %2zu bytes\n", sizeof a);
    printf("p: %2zu bytes\n", sizeof p);
    printf("%d %d\n", a[3], p[3]);
    return 0;
}
