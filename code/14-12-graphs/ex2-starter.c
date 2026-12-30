#include <stdio.h>

enum { ROWS = 5, COLUMNS = 9 };

static char map[ROWS][COLUMNS + 1] = {
    "##..#....",
    "#...###..",
    "......#..",
    ".##......",
    ".##....#.",
};

static void sink(int row, int column)
{
    /* your code here */
    map[row][column] = '.';
}

int main(void)
{
    int islands = 0;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLUMNS; c++) {
            if (map[r][c] == '#') {
                islands++;
                sink(r, c);
            }
        }
    }
    printf("%d islands\n", islands);
    return 0;
}
