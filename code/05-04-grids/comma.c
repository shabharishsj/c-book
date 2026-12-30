#include <stdio.h>

int main(void)
{
    int grid[3][4] = {{0}};

    grid[1, 2] = 5;
    printf("%d\n", grid[1][2]);
    return 0;
}
