#include <stdio.h>
#include <stdlib.h>

enum { MOST = 100 };

static void sink(int *items, int count)
{
    int i = 0;

    while (2 * i + 1 < count) {
        int child = 2 * i + 1;

        if (child + 1 < count && items[child + 1] < items[child]) {
            child++;
        }
        if (items[i] <= items[child]) {
            return;
        }

        int help = items[i];

        items[i] = items[child];
        items[child] = help;
        i = child;
    }
}

static void put(int *items, int *count, int value)
{
    int i = (*count)++;

    /* move the parents down until the place for the value is found */
    while (i > 0 && value < items[(i - 1) / 2]) {
        items[i] = items[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    items[i] = value;
}

int main(int argc, char **argv)
{
    int items[MOST];
    int result[MOST];
    int count = 0;
    int value = 0;
    char *end = NULL;
    long k = argc == 2 ? strtol(argv[1], &end, 10) : 0;

    if (k < 1 || k > MOST || *end != '\0') {
        printf("k?\n");
        return 2;
    }
    while (scanf("%d", &value) == 1) {
        if (count < k) {
            put(items, &count, value);
        } else if (value > items[0]) {
            items[0] = value;
            sink(items, count);
        }
    }

    int found = count;

    while (count > 0) {
        result[count - 1] = items[0];
        items[0] = items[count - 1];
        count--;
        sink(items, count);
    }
    for (int i = 0; i < found; i++) {
        printf("%d ", result[i]);
    }
    printf("\n");
    return 0;
}
