#include <stddef.h>
#include <stdio.h>

int main(void)
{
    int a[8] = {0};
    int *p = &a[2];
    int *q = &a[7];
    ptrdiff_t distance = q - p;

    printf("%td\n", distance);
    printf("%td\n", p - q);
    printf("%d %d\n", p < q, p + 5 == q);
    return 0;
}
