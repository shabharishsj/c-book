#include <stdio.h>

/* The first place whose value is at least the limit, or n if there is none. */
static size_t first_at_least(const int *items, size_t n, int limit)
{
    size_t low = 0;
    size_t high = n;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (items[middle] < limit) {
            low = middle + 1;           /* a "no": the border is behind it */
        } else {
            high = middle;              /* a "yes": the border is here or before */
        }
    }
    return low;
}

int main(void)
{
    const int ages[] = {9, 11, 14, 14, 16, 20};
    size_t n = sizeof ages / sizeof ages[0];
    size_t from = first_at_least(ages, n, 14);
    size_t to = first_at_least(ages, n, 17);

    printf("first with at least 14: place %zu\n", from);
    printf("from 14 to 16: %zu people\n", to - from);
    printf("a 12 would belong at place %zu\n", first_at_least(ages, n, 12));
    printf("at least 99: place %zu of %zu\n", first_at_least(ages, n, 99), n);
    return 0;
}
