#include <stdio.h>

int main(void)
{
    int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
    int *row[3] = grid;

    printf("%d\n", row[1][0]);
    return 0;
}
