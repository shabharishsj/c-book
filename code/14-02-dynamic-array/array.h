#ifndef ARRAY_H
#define ARRAY_H

#include <stdbool.h>
#include <stddef.h>

/* A growing array of int. Begin with: struct array a = {0}; */
struct array {
    int *items;
    size_t count;               /* so many are in use */
    size_t capacity;            /* so many have room */
};

/* All functions that return bool: false if there is not enough memory,
   and then nothing has changed. */

/* Makes sure that there is room for this many. Never makes it smaller. */
bool array_reserve(struct array *a, size_t capacity);
/* Appends at the end. */
bool array_push(struct array *a, int value);
/* place may be 0 to count. With count, it appends. */
bool array_insert(struct array *a, size_t place, int value);

/* place must be below count */
void array_remove(struct array *a, size_t place);
void array_remove_fast(struct array *a, size_t place);

void array_free(struct array *a);

#endif
