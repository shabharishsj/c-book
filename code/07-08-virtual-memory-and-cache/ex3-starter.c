#include <stdio.h>

enum { ROWS = 1000, COLS = 5000 };

static int grid[ROWS][COLS];

int main(void)
{
    long sum = 0;

    for (int c = 0; c < COLS; c++) {
        for (int r = 0; r < ROWS; r++) {
            grid[r][c] = r + c;
        }
    }
    for (int c = 0; c < COLS; c++) {
        int largest = 0;

        for (int r = 0; r < ROWS; r++) {
            if (grid[r][c] < largest) {
                largest = grid[r][c];
            }
        }
        sum += largest;
    }
    printf("sum of the largest: %ld\n", sum);
    return 0;
}
