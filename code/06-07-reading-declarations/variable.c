#include <stdio.h>

long total(int rows, int cols, int (*grid)[cols])
{
    long sum = 0;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            sum += grid[r][c];
        }
    }
    return sum;
}

int main(void)
{
    int small[2][2] = {{1, 2}, {3, 4}};
    int wide[1][5] = {{1, 2, 3, 4, 5}};

    printf("%ld %ld\n", total(2, 2, small), total(1, 5, wide));
    return 0;
}
