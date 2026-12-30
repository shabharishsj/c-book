#ifndef SET_H
#define SET_H

#include <stdbool.h>
#include <stddef.h>

/* A set of whole numbers. Each one is in it at most once. */
struct set;

struct set *set_new(void);                      /* NULL if there is no memory */
void set_free(struct set *s);                   /* NULL is allowed */
bool set_add(struct set *s, int value);         /* false: no memory */
bool set_contains(const struct set *s, int value);
size_t set_count(const struct set *s);

#endif
