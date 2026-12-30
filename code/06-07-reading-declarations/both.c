#include <stdio.h>

int main(void)
{
    int grid[3][4] = {{1, 2, 3, 4}, {5, 6, 7, 8}, {9, 10, 11, 12}};

    int *list[3] = {grid[0], grid[1], grid[2]};
    int (*row)[4] = grid;

    printf("list: %zu bytes, row: %zu bytes\n", sizeof list, sizeof row);
    printf("%d %d\n", list[2][1], (*row)[1]);

    row++;
    printf("%d %d\n", (*row)[1], row[1][1]);
    return 0;
}
