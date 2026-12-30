#include <stdio.h>

enum { MOST = 100000 };

/* Changes the order of the array. k must be from 0 to n - 1. */
static int kth_smallest(int *items, int n, int k)
{
    int first = 0;
    int last = n - 1;

    while (first < last) {
        int pivot = items[first + (last - first) / 2];
        int low = first;
        int high = last;

        while (low <= high) {
            while (items[low] < pivot) {
                low++;
            }
            while (items[high] > pivot) {
                high--;
            }
            if (low <= high) {
                int help = items[low];

                items[low++] = items[high];
                items[high--] = help;
            }
        }
        if (k <= high) {
            last = high;
        } else if (k >= low) {
            first = low;
        } else {
            break;
        }
    }
    return items[k];
}

int main(void)
{
    static int items[MOST];
    int k = 0;
    int n = 0;

    if (scanf("%d %d", &k, &n) != 2 || n < 1 || n > MOST || k < 0 || k >= n) {
        return 1;
    }
    for (int i = 0; i < n; i++) {
        if (scanf("%d", &items[i]) != 1) {
            return 1;
        }
    }
    printf("%d\n", kth_smallest(items, n, k));
    return 0;
}
