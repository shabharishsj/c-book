#ifndef TABLE_H
#define TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Text keys with int values. Begin with: struct table t = {0}; */
struct entry {
    char *key;
    int value;
    uint32_t hash;
    struct entry *next;
};

struct table {
    struct entry **places;      /* each one is the head of a list */
    size_t place_count;         /* 0 or a power of two */
    size_t count;               /* number of entries */
};

/* Creates the entry or changes its value. false if there is no memory. */
bool table_set(struct table *t, const char *key, int value);

/* The address of the value, or NULL. Valid until the entry is removed. */
int *table_get(const struct table *t, const char *key);

/* false if the key was not there */
bool table_remove(struct table *t, const char *key);

void table_free(struct table *t);

#endif
