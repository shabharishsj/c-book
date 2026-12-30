#include <stdio.h>

int main(void)
{
    int a[6] = {5, 10, 15, 20, 25, 30};
    int *p = a + 3;
    int *q = &a[4];

    printf("%d\n", *p + *q);
    printf("%d\n", p[2]);
    printf("%td\n", q - p);
    p += 3;
    printf("%d\n", p == q);
    return 0;
}
