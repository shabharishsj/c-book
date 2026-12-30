#include <stdio.h>
#include <stdlib.h>

static long long comparisons = 0;

static int compare(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;

    comparisons++;
    return (x > y) - (x < y);
}

int main(void)
{
    static int numbers[10000];

    for (int n = 10; n <= 10000; n *= 10) {
        for (int i = 0; i < n; i++) {
            numbers[i] = (i * 7919) % n;    /* mixed, but no number twice */
        }
        comparisons = 0;
        qsort(numbers, (size_t)n, sizeof numbers[0], compare);
        for (int i = 1; i < n; i++) {
            comparisons++;
            if (numbers[i] == numbers[i - 1]) {
                printf("%d is there twice\n", numbers[i]);
            }
        }
        printf("%6d customers: %10lld comparisons\n", n, comparisons);
    }
    return 0;
}
