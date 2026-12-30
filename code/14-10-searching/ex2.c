#include <limits.h>
#include <stdio.h>

static size_t first_at_least(const int *items, size_t n, int limit)
{
    size_t low = 0;
    size_t high = n;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (items[middle] < limit) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low;
}

static size_t count_between(const int *items, size_t n, int from, int to)
{
    if (from > to) {
        return 0;
    }

    size_t behind = to == INT_MAX ? n : first_at_least(items, n, to + 1);

    return behind - first_at_least(items, n, from);
}

int main(void)
{
    const int items[] = {3, 3, 5, 8, 8, 8, 10, INT_MAX};

    printf("%zu ", count_between(items, 8, 3, 8));
    printf("%zu ", count_between(items, 8, 6, 7));
    printf("%zu ", count_between(items, 8, 10, INT_MAX));
    printf("%zu\n", count_between(items, 8, 8, 3));
    return 0;
}
