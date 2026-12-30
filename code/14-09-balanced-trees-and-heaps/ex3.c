#include <stdio.h>

static int items[20];
static int count = 0;

static void swap(int a, int b)
{
    int help = items[a];

    items[a] = items[b];
    items[b] = help;
}

static void put(int value)
{
    int i = count++;

    items[i] = value;
    while (i > 0 && items[i] < items[(i - 1) / 2]) {
        swap(i, (i - 1) / 2);
        i = (i - 1) / 2;
    }
}

static int take(void)
{
    int result = items[0];
    int i = 0;

    items[0] = items[--count];
    while (2 * i + 1 < count) {
        int child = 2 * i + 1;

        if (child + 1 < count && items[child + 1] < items[child]) {
            child++;
        }
        if (items[i] <= items[child]) {
            break;
        }
        swap(i, child);
        i = child;
    }
    return result;
}

int main(void)
{
    const int values[] = {4, 9, 1, 7, 3, 8, 2};

    for (int i = 0; i < 7; i++) {
        put(values[i]);
    }
    while (count > 0) {
        printf("%d ", take());
    }
    printf("\n");
    return 0;
}
