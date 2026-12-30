#include <stdio.h>

int main(void)
{
    int n = 1;
    int m = 2;
    const int *b = &n;
    int *const c = &n;

    *b = 5;
    c = &m;
    printf("%d %d\n", *b, *c);
    return 0;
}
