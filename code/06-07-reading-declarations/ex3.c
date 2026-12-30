#include <stdio.h>

int row_sum(const int (*row)[3])
{
    int sum = 0;

    for (int i = 0; i < 3; i++) {
        sum += (*row)[i];
    }
    return sum;
}

int main(void)
{
    const int grid[3][3] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}};

    for (int r = 0; r < 3; r++) {
        printf("%d\n", row_sum(&grid[r]));
    }
    return 0;
}
