#include <stdio.h>

/* Are two of the numbers equal? Counts the comparisons. */
static long long count_comparisons(const int *numbers, int n)
{
    long long comparisons = 0;

    for (int i = 0; i < n; i++) {
        for (int k = i + 1; k < n; k++) {
            comparisons++;
            if (numbers[i] == numbers[k]) {
                return comparisons;
            }
        }
    }
    return comparisons;
}

int main(void)
{
    static int numbers[10000];

    for (int i = 0; i < 10000; i++) {
        numbers[i] = i;                 /* no number is there twice */
    }
    for (int n = 10; n <= 10000; n *= 10) {
        printf("%6d customers: %10lld comparisons\n", n, count_comparisons(numbers, n));
    }
    return 0;
}
