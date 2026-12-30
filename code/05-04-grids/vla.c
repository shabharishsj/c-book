#include <stdio.h>

void print_stars(int rows, int cols, char grid[rows][cols])
{
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            printf("%c", grid[r][c]);
        }
        printf("\n");
    }
}

int main(void)
{
    int rows = 0;
    int cols = 0;

    printf("Rows and columns (1-20): ");
    if (scanf("%d %d", &rows, &cols) != 2 || rows < 1 || rows > 20 || cols < 1 || cols > 20) {
        return 1;
    }

    char grid[rows][cols];

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            grid[r][c] = (r + c) % 2 == 0 ? '#' : '.';
        }
    }
    print_stars(rows, cols, grid);
    return 0;
}
