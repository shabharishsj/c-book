#include <stdio.h>

enum { ROWS = 2, COLS = 5 };

int main(void)
{
    int grid[ROWS][COLS] = {{1, 2, 3, 4, 5}, {6, 7, 8, 9, 10}};
    int total = 0;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            total += grid[c][r];
        }
    }
    printf("finished\n");
    return total > 1000000;    /* only so that total is used */
}
