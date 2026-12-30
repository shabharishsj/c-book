#include <stdio.h>
#include <string.h>

enum { N = 2000 };

static long comparisons;

static int less(int a, int b)
{
    comparisons++;
    return a < b;
}

static void insertion_sort(int *items, int n)
{
    for (int i = 1; i < n; i++) {
        int card = items[i];
        int k = i;

        while (k > 0 && less(card, items[k - 1])) {
            items[k] = items[k - 1];
            k--;
        }
        items[k] = card;
    }
}

static void merge_sort(int *items, int n)
{
    static int help[N];
    int middle = n / 2;
    int a = 0;
    int b = middle;

    if (n < 2) {
        return;
    }
    merge_sort(items, middle);
    merge_sort(items + middle, n - middle);
    for (int i = 0; i < n; i++) {
        if (b == n || (a < middle && !less(items[b], items[a]))) {
            help[i] = items[a++];
        } else {
            help[i] = items[b++];
        }
    }
    memcpy(items, help, (size_t)n * sizeof *items);
}

static void quick_sort(int *items, int n)
{
    int low = 0;
    int high = n - 1;

    if (n < 2) {
        return;
    }

    int pivot = items[n / 2];

    while (low <= high) {
        while (less(items[low], pivot)) {
            low++;
        }
        while (less(pivot, items[high])) {
            high--;
        }
        if (low <= high) {
            int swap = items[low];

            items[low++] = items[high];
            items[high--] = swap;
        }
    }
    quick_sort(items, high + 1);
    quick_sort(items + low, n - low);
}

static void test(const char *name, void (*sort)(int *, int))
{
    static int items[N];

    printf("%-10s", name);
    for (int order = 0; order < 3; order++) {
        for (int i = 0; i < N; i++) {
            items[i] = order == 0 ? (int)(i * 7919L % N) : order == 1 ? i : N - i;
        }
        comparisons = 0;
        sort(items, N);
        for (int i = 1; i < N; i++) {
            if (items[i - 1] > items[i]) {
                printf(" WRONG");
                break;
            }
        }
        printf(" %9ld", comparisons);
    }
    printf("\n");
}

int main(void)
{
    printf("%-10s %9s %9s %9s\n", "", "mixed", "sorted", "reversed");
    test("insertion", insertion_sort);
    test("merge", merge_sort);
    test("quick", quick_sort);
    return 0;
}
