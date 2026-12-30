#ifndef INT_LIST_H
#define INT_LIST_H

#include <stdbool.h>
#include <stddef.h>

/* A list that grows as needed. Begin with {0}, and end with int_list_free. */
struct int_list {
    int *items;
    size_t count;
    size_t capacity;
};

/* Returns false, and changes nothing, if there is not enough memory. */
bool int_list_add(struct int_list *list, int value);

long int_list_sum(const struct int_list *list);

/* Afterwards, the list is empty and can be used again. */
void int_list_free(struct int_list *list);

#endif
