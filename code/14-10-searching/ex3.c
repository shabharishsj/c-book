#include <stdio.h>

static int find(const int *items, int n, int wanted)
{
    int low = 0;
    int high = n;

    while (low < high) {
        int middle = low + (high - low) / 2;

        if (items[middle] < wanted) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low < n && items[low] == wanted ? low : -1;
}

int main(void)
{
    const int items[] = {10, 20, 30, 40, 50};

    for (int wanted = 5; wanted <= 55; wanted += 5) {
        printf("%d ", find(items, 5, wanted));
    }
    printf("\n");
    return 0;
}
