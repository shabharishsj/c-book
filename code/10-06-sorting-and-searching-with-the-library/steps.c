#include <stdio.h>
#include <stdlib.h>

static int calls = 0;

static int compare_ints(const void *a, const void *b)
{
    const int *x = a;
    const int *y = b;

    calls++;
    return (*x > *y) - (*x < *y);
}

int main(void)
{
    enum { MANY = 1000000 };
    int *list = malloc(MANY * sizeof *list);

    if (list == NULL) {
        return 1;
    }
    for (int i = 0; i < MANY; i++) {
        list[i] = i * 2;
    }
    for (size_t count = 10; count <= MANY; count *= 10) {
        int missing = -1;                       /* not in the list */

        calls = 0;
        if (bsearch(&missing, list, count, sizeof *list, compare_ints) == NULL) {
            printf("%7zu elements: %2d comparisons\n", count, calls);
        }
    }
    free(list);
    return 0;
}
