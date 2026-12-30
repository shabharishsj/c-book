#include <stdio.h>
#include <string.h>

struct item {
    int key;
    char mark;
};

static void merge(struct item *items, int middle, int n, struct item *help)
{
    int a = 0;
    int b = middle;

    for (int i = 0; i < n; i++) {
        if (b == n || (a < middle && items[a].key <= items[b].key)) {
            help[i] = items[a++];
        } else {
            help[i] = items[b++];
        }
    }
    memcpy(items, help, (size_t)n * sizeof *items);
}

static void merge_sort(struct item *items, int n, struct item *help)
{
    if (n < 2) {
        return;
    }
    merge_sort(items, n / 2, help);
    merge_sort(items + n / 2, n - n / 2, help);
    merge(items, n / 2, n, help);
}

int main(void)
{
    struct item items[] = {{3, 'a'}, {1, 'a'}, {3, 'b'}, {2, 'a'}, {1, 'b'}, {3, 'c'}, {1, 'c'}};
    struct item help[7];

    merge_sort(items, 7, help);
    for (int i = 0; i < 7; i++) {
        printf("%d%c ", items[i].key, items[i].mark);
    }
    printf("\n");
    return 0;
}
