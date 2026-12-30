#ifndef HISTORY_H
#define HISTORY_H

#include <stdbool.h>

/* Remembers the last HISTORY_SIZE readings.
   Create it with {0}. Do not touch the members. */

enum { HISTORY_SIZE = 4 };

struct history {
    int values[HISTORY_SIZE];
    int next;                   /* the place for the next one */
    int count;
};

/* Stores a value. If the history is full, the oldest one is forgotten. */
void history_add(struct history *h, int value);

/* How many readings are stored? From 0 to HISTORY_SIZE. */
int history_count(const struct history *h);

/* Average of the stored readings, rounded towards zero.
   Returns false, and does not touch *average, if there are none. */
bool history_average(const struct history *h, int *average);

#endif
