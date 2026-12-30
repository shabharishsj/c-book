#include "ex5-set.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct set {
    int *values;                /* sorted, no duplicates */
    size_t count;
    size_t capacity;
};

/* The first place whose value is not smaller. From 0 to count. */
static size_t position(const struct set *s, int value)
{
    size_t low = 0;
    size_t high = s->count;

    while (low < high) {
        size_t middle = low + (high - low) / 2;

        if (s->values[middle] < value) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low;
}

struct set *set_new(void)
{
    return calloc(1, sizeof(struct set));
}

void set_free(struct set *s)
{
    if (s != NULL) {
        free(s->values);
        free(s);
    }
}

bool set_contains(const struct set *s, int value)
{
    size_t p = position(s, value);

    return p < s->count && s->values[p] == value;
}

static bool grow(struct set *s)
{
    size_t capacity = s->capacity == 0 ? 8 : s->capacity * 2;

    if (capacity > SIZE_MAX / sizeof *s->values) {
        return false;
    }

    int *larger = realloc(s->values, capacity * sizeof *larger);

    if (larger == NULL) {
        return false;
    }
    s->values = larger;
    s->capacity = capacity;
    return true;
}

bool set_add(struct set *s, int value)
{
    size_t p = position(s, value);

    if (p < s->count && s->values[p] == value) {
        return true;
    }
    if (s->count == s->capacity && !grow(s)) {
        return false;
    }
    memmove(s->values + p + 1, s->values + p, (s->count - p) * sizeof *s->values);
    s->values[p] = value;
    s->count++;
    return true;
}

size_t set_count(const struct set *s)
{
    return s->count;
}
