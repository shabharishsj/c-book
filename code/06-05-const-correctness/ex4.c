#include <assert.h>
#include <stdio.h>

const int *find_largest(const int *list, size_t count)
{
    const int *best = list;

    if (count == 0) {
        return NULL;
    }
    for (const int *p = list + 1; p < list + count; p++) {
        if (*p > *best) {
            best = p;
        }
    }
    return best;
}

void swap(int *x, int *y)
{
    int temp = *x;

    *x = *y;
    *y = temp;
}

int main(void)
{
    int list[] = {4, 8, 15, 16, 2};
    size_t count = sizeof list / sizeof list[0];
    const int *largest = find_largest(list, count);

    assert(find_largest(list, 0) == NULL);
    assert(largest != NULL);

    size_t where = (size_t)(largest - list);

    printf("largest: %d at index %zu\n", *largest, where);
    swap(&list[where], &list[count - 1]);
    for (size_t i = 0; i < count; i++) {
        printf("%d ", list[i]);
    }
    printf("\n");
    return 0;
}
