#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

enum { ROWS = 4, COLS = 5 };

/* Outside of the board, there is nothing. */
bool is_mine(const bool mine[ROWS][COLS], int r, int c)
{
    return r >= 0 && r < ROWS && c >= 0 && c < COLS && mine[r][c];
}

int count_neighbours(const bool mine[ROWS][COLS], int r, int c)
{
    int count = 0;

    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if ((dr != 0 || dc != 0) && is_mine(mine, r + dr, c + dc)) {
                count++;
            }
        }
    }
    return count;
}

int main(void)
{
    const bool mine[ROWS][COLS] = {
        {true, false, false, false, false},
        {false, false, false, true, false},
        {false, false, false, true, false},
        {true, false, false, false, false}
    };

    assert(count_neighbours(mine, 0, 0) == 0);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (mine[r][c]) {
                printf(" *");
            } else {
                printf(" %d", count_neighbours(mine, r, c));
            }
        }
        printf("\n");
    }
    return 0;
}
