#ifndef VECTOR_H
#define VECTOR_H

#include <stdbool.h>
#include <stddef.h>

/* A growing array of elements with a fixed size. */
struct vector {
    unsigned char *bytes;
    size_t item_size;
    size_t count;
    size_t capacity;
};

struct vector vector_new(size_t item_size);
bool vector_push(struct vector *v, const void *item);   /* copies item_size bytes */
void *vector_at(const struct vector *v, size_t place);  /* valid until the next push */
void vector_free(struct vector *v);

#endif
