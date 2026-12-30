#include <stdio.h>

static void sink(int *items, int count, int i)
{
    for (;;) {
        int largest = i;

        for (int child = 2 * i + 1; child <= 2 * i + 2; child++) {
            if (child < count && items[child] > items[largest]) {
                largest = child;
            }
        }
        if (largest == i) {
            return;
        }

        int help = items[i];

        items[i] = items[largest];
        items[largest] = help;
        i = largest;
    }
}

static void heapsort_ints(int *items, int count)
{
    for (int i = count / 2 - 1; i >= 0; i--) {
        sink(items, count, i);
    }
    for (int last = count - 1; last > 0; last--) {
        int help = items[0];

        items[0] = items[last];
        items[last] = help;
        sink(items, last, 0);
    }
}

int main(void)
{
    int items[] = {5, 2, 9, 1, 7, 3, 8};

    heapsort_ints(items, 7);
    for (int i = 0; i < 7; i++) {
        printf("%d ", items[i]);
    }
    printf("\n");
    return 0;
}
