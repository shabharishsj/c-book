#include "array.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { FIRST_CAPACITY = 8 };

bool array_reserve(struct array *a, size_t capacity)
{
    if (capacity <= a->capacity) {
        return true;
    }
    if (capacity > SIZE_MAX / sizeof *a->items) {
        return false;
    }

    int *items = realloc(a->items, capacity * sizeof *items);

    if (items == NULL) {
        return false;
    }
    a->items = items;
    a->capacity = capacity;
    return true;
}

/* Makes room for one more. */
static bool grow(struct array *a)
{
    if (a->count < a->capacity) {
        return true;
    }
    if (a->capacity > SIZE_MAX / 2) {
        return false;
    }
    return array_reserve(a, a->capacity == 0 ? FIRST_CAPACITY : a->capacity * 2);
}

bool array_push(struct array *a, int value)
{
    if (!grow(a)) {
        return false;
    }
    a->items[a->count] = value;
    a->count++;
    return true;
}

bool array_insert(struct array *a, size_t place, int value)
{
    assert(place <= a->count);
    if (!grow(a)) {
        return false;
    }
    memmove(&a->items[place + 1], &a->items[place],
            (a->count - place) * sizeof *a->items);
    a->items[place] = value;
    a->count++;
    return true;
}

void array_remove(struct array *a, size_t place)
{
    assert(place < a->count);
    a->count--;
    memmove(&a->items[place], &a->items[place + 1],
            (a->count - place) * sizeof *a->items);
}

void array_remove_fast(struct array *a, size_t place)
{
    assert(place < a->count);
    a->count--;
    a->items[place] = a->items[a->count];
}

void array_free(struct array *a)
{
    free(a->items);
    *a = (struct array){0};
}
