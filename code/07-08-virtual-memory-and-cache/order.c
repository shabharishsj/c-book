#include <stdio.h>
#include <time.h>

enum { N = 4000 };

static int grid[N][N];

int main(void)
{
    long sum = 0;

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            grid[r][c] = 1;
        }
    }

    clock_t start = clock();

    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            sum += grid[r][c];
        }
    }

    clock_t middle = clock();

    for (int c = 0; c < N; c++) {
        for (int r = 0; r < N; r++) {
            sum += grid[r][c];
        }
    }

    clock_t end = clock();

    printf("sum     %ld\n", sum);
    printf("rows    %5.1f ms\n", 1000.0 * (double)(middle - start) / CLOCKS_PER_SEC);
    printf("columns %5.1f ms\n", 1000.0 * (double)(end - middle) / CLOCKS_PER_SEC);
    return 0;
}
