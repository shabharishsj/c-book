#include "vector.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct vector vector_new(size_t item_size)
{
    assert(item_size > 0);
    return (struct vector){.item_size = item_size};
}

bool vector_push(struct vector *v, const void *item)
{
    if (v->count == v->capacity) {
        size_t capacity = v->capacity == 0 ? 8 : v->capacity * 2;

        if (v->capacity > SIZE_MAX / 2 || capacity > SIZE_MAX / v->item_size) {
            return false;
        }

        unsigned char *bytes = realloc(v->bytes, capacity * v->item_size);

        if (bytes == NULL) {
            return false;
        }
        v->bytes = bytes;
        v->capacity = capacity;
    }
    memcpy(v->bytes + v->count * v->item_size, item, v->item_size);
    v->count++;
    return true;
}

void *vector_at(const struct vector *v, size_t place)
{
    assert(place < v->count);
    return v->bytes + place * v->item_size;
}

void vector_free(struct vector *v)
{
    free(v->bytes);
    *v = (struct vector){.item_size = v->item_size};
}
