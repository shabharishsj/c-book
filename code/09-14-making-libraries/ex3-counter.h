#ifndef COUNTER_H
#define COUNTER_H

#include <stdbool.h>

/* Create it with {.limit = ...}. Do not touch the members. */
struct counter {
    int value;
    int limit;
};

/* Returns false, and changes nothing, if the limit is reached. */
bool counter_add(struct counter *c);

int counter_value(const struct counter *c);

#endif
