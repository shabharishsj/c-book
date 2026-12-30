#include <stdio.h>

int main(void)
{
    int n = 1;
    int m = 2;

    int *a = &n;                /* everything may change */
    const int *b = &n;          /* not the target */
    int *const c = &n;          /* not the pointer */
    const int *const d = &n;    /* neither of them */

    *a = 10;
    a = &m;
    b = &m;
    *c = 30;

    printf("%d %d %d %d\n", *a, *b, *c, *d);
    return 0;
}
