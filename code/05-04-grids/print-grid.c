#include <stdio.h>

enum { COLS = 4 };

void print_grid(int grid[][COLS], int rows)
{
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < COLS; c++) {
            printf("%3d", grid[r][c]);
        }
        printf("\n");
    }
}

void fill_table(int grid[][COLS], int rows)
{
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < COLS; c++) {
            grid[r][c] = (r + 1) * (c + 1);
        }
    }
}

int main(void)
{
    int small[2][COLS] = {{0}};

    fill_table(small, 2);
    print_grid(small, 2);
    return 0;
}
