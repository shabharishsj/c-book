#include <stdio.h>

int main(void)
{
    char g[3][5] = {{0}};

    printf("one column further: %td byte\n", &g[1][3] - &g[1][2]);
    printf("one row further:    %zu bytes\n", sizeof g[0]);
    printf("the whole grid:     %zu bytes\n", sizeof g);
    return 0;
}
