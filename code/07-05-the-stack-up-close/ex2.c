#include <stdio.h>

enum { COUNT = 1000 };

static int deepest = 0;

/* Looks for wanted in list[low] to list[high - 1]. Hands back the index or -1. */
int search(const int *list, int low, int high, int wanted, int depth)
{
    if (depth > deepest) {
        deepest = depth;
    }
    if (low >= high) {
        return -1;
    }

    int middle = low + (high - low) / 2;

    if (list[middle] == wanted) {
        return middle;
    }
    if (list[middle] < wanted) {
        return search(list, middle + 1, high, wanted, depth + 1);
    }
    return search(list, low, middle, wanted, depth + 1);
}

int main(void)
{
    int list[COUNT];

    for (int i = 0; i < COUNT; i++) {
        list[i] = 2 * i;
    }

    int found = search(list, 0, COUNT, 1554, 1);

    printf("found at %d, %d calls deep\n", found, deepest);
    return 0;
}
