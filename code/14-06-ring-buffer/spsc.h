#ifndef SPSC_H
#define SPSC_H

#include <stdatomic.h>
#include <stdbool.h>

enum { SPSC_SIZE = 64 };        /* must be a power of two */

/* For exactly ONE producer and ONE consumer. They may be two threads,
   or an interrupt function and the main program. */
struct spsc {
    int items[SPSC_SIZE];
    atomic_uint in;             /* written only by the producer */
    atomic_uint out;            /* written only by the consumer */
};

/* Only the producer calls this. false if it is full. */
static inline bool spsc_put(struct spsc *q, int item)
{
    unsigned int in = atomic_load_explicit(&q->in, memory_order_relaxed);
    unsigned int out = atomic_load_explicit(&q->out, memory_order_acquire);

    if (in - out == SPSC_SIZE) {
        return false;
    }
    q->items[in % SPSC_SIZE] = item;
    atomic_store_explicit(&q->in, in + 1, memory_order_release);
    return true;
}

/* Only the consumer calls this. false if it is empty. */
static inline bool spsc_take(struct spsc *q, int *item)
{
    unsigned int out = atomic_load_explicit(&q->out, memory_order_relaxed);
    unsigned int in = atomic_load_explicit(&q->in, memory_order_acquire);

    if (in == out) {
        return false;
    }
    *item = q->items[out % SPSC_SIZE];
    atomic_store_explicit(&q->out, out + 1, memory_order_release);
    return true;
}

#endif
