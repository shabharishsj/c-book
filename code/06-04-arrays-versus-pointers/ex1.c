#include <stdio.h>

int main(void)
{
    char a[8] = "tree";
    const char *b = "tree";
    int c[2] = {0};
    int *d = c;

    printf("%zu %zu\n", sizeof a, sizeof b);
    printf("%zu %zu\n", sizeof c, sizeof d);
    printf("%zu %zu\n", sizeof c[0], sizeof *b);
    printf("%d\n", d == c);
    return 0;
}
