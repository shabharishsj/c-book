#include "ex4-int_list.h"

#include <stdint.h>
#include <stdlib.h>

static bool grow(struct int_list *list)
{
    size_t capacity = list->capacity == 0 ? 8 : list->capacity * 2;

    if (capacity > SIZE_MAX / sizeof *list->items) {
        return false;
    }

    int *larger = realloc(list->items, capacity * sizeof *larger);

    if (larger == NULL) {
        return false;
    }
    list->items = larger;
    list->capacity = capacity;
    return true;
}

bool int_list_add(struct int_list *list, int value)
{
    if (list->count == list->capacity && !grow(list)) {
        return false;
    }
    list->items[list->count] = value;
    list->count++;
    return true;
}

long int_list_sum(const struct int_list *list)
{
    long sum = 0;

    for (size_t i = 0; i < list->count; i++) {
        sum += list->items[i];
    }
    return sum;
}

void int_list_free(struct int_list *list)
{
    free(list->items);
    *list = (struct int_list){0};
}
