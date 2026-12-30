#include <stdio.h>

enum { N = 5000 };

static long comparisons = 0;

static void swap(int *a, int *b)
{
    int help = *a;

    *a = *b;
    *b = help;
}

static void quick_sort(int *items, int n)
{
    if (n < 2) {
        return;
    }

    swap(&items[0], &items[n / 2]);

    int pivot = items[0];
    int border = 0;             /* so many are smaller than the pivot */

    for (int i = 1; i < n; i++) {
        comparisons++;
        if (items[i] < pivot) {
            border++;
            swap(&items[i], &items[border]);
        }
    }
    swap(&items[0], &items[border]);
    quick_sort(items, border);
    quick_sort(items + border + 1, n - border - 1);
}

int main(void)
{
    static int items[N];
    int sorted = 1;

    for (int i = 0; i < N; i++) {
        items[i] = i;
    }
    quick_sort(items, N);
    for (int i = 1; i < N; i++) {
        sorted = sorted && items[i - 1] <= items[i];
    }
    printf("%s, %s\n", sorted ? "sorted" : "wrong", comparisons < 100000 ? "fast" : "slow");
    return 0;
}
