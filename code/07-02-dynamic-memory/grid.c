#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    size_t rows = 3;
    size_t cols = 4;
    int *grid = calloc(rows * cols, sizeof *grid);

    if (grid == NULL) {
        return 1;
    }
    for (size_t r = 0; r < rows; r++) {
        for (size_t c = 0; c < cols; c++) {
            grid[r * cols + c] = (int)(r * 10 + c);
        }
    }
    printf("%d %d\n", grid[1 * cols + 2], grid[2 * cols + 3]);
    free(grid);
    return 0;
}
