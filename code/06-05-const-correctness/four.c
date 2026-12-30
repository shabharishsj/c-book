#include <stdio.h>

int main(void)
{
    int n = 1;
    int m = 2;

    int *a = &n;                /* everything may change */
    const int *b = &n;          /* *b must not change */
    int *const c = &n;          /* c must not change */
    const int *const d = &n;    /* neither may change */

    *a = 10;
    a = &m;
    b = &m;
    *c = 30;

    printf("%d %d %d %d\n", *a, *b, *c, *d);
    return 0;
}
