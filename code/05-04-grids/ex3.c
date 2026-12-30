#include <stdio.h>

enum { N = 3 };

int main(void)
{
    char from[N][N] = {{'#', '.', '.'}, {'#', '.', '.'}, {'#', '#', '#'}};
    char to[N][N] = {{0}};

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            to[c][N - 1 - r] = from[r][c];
        }
    }

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            printf("%c", to[r][c]);
        }
        printf("\n");
    }
    return 0;
}
