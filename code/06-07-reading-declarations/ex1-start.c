#include <stdio.h>

int main(void)
{
    char *a[6];
    char (*b)[6];
    int c[2][3];
    int (*d)[3] = c;

    printf("%zu\n", sizeof a);
    printf("%zu\n", sizeof b);
    printf("%zu\n", sizeof *b);
    printf("%zu %zu %zu\n", sizeof c, sizeof d, sizeof *d);
    return 0;
}
