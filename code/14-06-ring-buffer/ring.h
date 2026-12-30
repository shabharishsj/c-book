#ifndef RING_H
#define RING_H

#include <stdbool.h>

enum { RING_SIZE = 8 };         /* must be a power of two */

_Static_assert((RING_SIZE & (RING_SIZE - 1)) == 0, "RING_SIZE must be a power of two");

/* A queue with a fixed size. Begin with: struct ring r = {0}; */
struct ring {
    int items[RING_SIZE];
    unsigned int in;            /* how many were ever put in */
    unsigned int out;           /* how many were ever taken out */
};

static inline unsigned int ring_count(const struct ring *r)
{
    return r->in - r->out;
}

/* false if it is full */
static inline bool ring_put(struct ring *r, int item)
{
    if (ring_count(r) == RING_SIZE) {
        return false;
    }
    r->items[r->in % RING_SIZE] = item;
    r->in++;
    return true;
}

/* false if it is empty */
static inline bool ring_take(struct ring *r, int *item)
{
    if (ring_count(r) == 0) {
        return false;
    }
    *item = r->items[r->out % RING_SIZE];
    r->out++;
    return true;
}

#endif
