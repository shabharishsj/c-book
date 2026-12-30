#include <stdio.h>

static int is_there(const int *items, size_t n, int wanted)
{
    size_t low = 0;
    size_t high = n;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (items[middle] < wanted) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low < n && items[low] == wanted;
}

int main(void)
{
    const int items[] = {8, 3, 5, 1, 9};        /* BROKEN: not sorted */

    printf("%d %d\n", is_there(items, 5, 9), is_there(items, 5, 8));
    return 0;
}
