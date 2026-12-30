#include <stdio.h>

/* The place of the value in the sorted array, or n if it is not there. */
static size_t find(const int *items, size_t n, int wanted)
{
    size_t low = 0;
    size_t high = n;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (items[middle] < wanted) {
            low = middle + 1;
        } else if (items[middle] > wanted) {
            high = middle;
        } else {
            return middle;
        }
    }
    return n;
}

int main(void)
{
    const int items[] = {2, 3, 5, 7, 11, 13, 17};

    for (int wanted = 0; wanted <= 18; wanted++) {
        size_t place = find(items, 7, wanted);

        if (place < 7) {
            printf("%d at %zu, ", wanted, place);
        }
    }
    printf("empty: %zu\n", find(items, 0, 5));
    return 0;
}
