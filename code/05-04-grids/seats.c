#include <stdio.h>

enum { ROWS = 3, COLS = 4 };

int main(void)
{
    int seats[ROWS][COLS] = {
        {1, 1, 0, 0},
        {0, 1, 1, 0},
        {0, 0, 0, 1}
    };

    seats[2][0] = 1;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            printf("%c ", seats[r][c] ? 'X' : '-');
        }
        printf("\n");
    }
    return 0;
}
