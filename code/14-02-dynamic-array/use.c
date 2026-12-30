#include <stdio.h>
#include "array.h"

static void show(const struct array *a)
{
    for (size_t i = 0; i < a->count; i++) {
        printf("%d ", a->items[i]);
    }
    printf("(%zu of %zu)\n", a->count, a->capacity);
}

int main(void)
{
    struct array a = {0};

    for (int i = 1; i <= 9; i++) {
        if (!array_push(&a, i * 10)) {
            return 1;
        }
    }
    show(&a);
    if (!array_insert(&a, 2, 25)) {
        return 1;
    }
    show(&a);
    array_remove(&a, 0);
    show(&a);
    array_remove_fast(&a, 0);
    show(&a);
    array_free(&a);
    return 0;
}
