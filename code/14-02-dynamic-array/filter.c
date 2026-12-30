#include <stdio.h>
#include "array.h"

/* Keeps only the numbers from low to high, in their order. */
static void keep_between(struct array *a, int low, int high)
{
    size_t write = 0;

    for (size_t read = 0; read < a->count; read++) {
        int value = a->items[read];

        if (value >= low && value <= high) {
            a->items[write] = value;
            write++;
        }
    }
    a->count = write;
}

int main(void)
{
    const int readings[] = {21, 20, 85, 22, -40, 19, 20};
    struct array a = {0};

    for (size_t i = 0; i < sizeof readings / sizeof readings[0]; i++) {
        if (!array_push(&a, readings[i])) {
            return 1;
        }
    }
    keep_between(&a, 0, 40);
    for (size_t i = 0; i < a.count; i++) {
        printf("%d ", a.items[i]);
    }
    printf("\n");
    array_free(&a);
    return 0;
}
