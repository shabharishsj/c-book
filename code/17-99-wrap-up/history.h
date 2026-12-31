#ifndef HISTORY_H
#define HISTORY_H

#include "ring.h"

enum { HISTORY = 128 };         /* so many readings are kept */

_Static_assert(RING_SIZE_OK(HISTORY), "HISTORY must be a power of two");

/* The last HISTORY readings. Start with {0}. */
struct history {
    int readings[HISTORY];
    struct ring ring;
};

struct summary {
    int lowest;
    int highest;
    int average;
};

void history_add(struct history *h, int value);
int history_count(const struct history *h);

/* All since the start, also those that were given up. */
unsigned int history_total(const struct history *h);

/* i = 0 is the oldest reading that is still there. */
int history_get(const struct history *h, int i);

/* There must be at least one reading. */
struct summary history_summary(const struct history *h);

#endif
