#include <stdio.h>
#include <time.h>

static int numbers[8000];

static int count_equal_pairs(int n)
{
    int pairs = 0;

    for (int i = 0; i < n; i++) {
        for (int k = i + 1; k < n; k++) {
            pairs += numbers[i] == numbers[k];
        }
    }
    return pairs;
}

int main(void)
{
    int pairs = 0;

    for (int n = 1000; n <= 8000; n *= 2) {
        clock_t start = clock();

        pairs += count_equal_pairs(n);

        double ms = 1000.0 * (double)(clock() - start) / CLOCKS_PER_SEC;

        printf("%5d: %7.2f ms\n", n, ms);
    }
    return pairs == 0;
}
