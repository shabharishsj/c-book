#ifndef SET_H
#define SET_H

#include <stdbool.h>
#include <stddef.h>

/* A set of whole numbers. Each one is in it at most once. */
struct set;

/* NULL if there is no memory. The caller must give it to set_free. */
struct set *set_new(void);
void set_free(struct set *s);                   /* NULL is allowed */

/* false: no memory. If the value is there already, nothing happens: true. */
bool set_add(struct set *s, int value);
bool set_contains(const struct set *s, int value);
size_t set_count(const struct set *s);

#endif
