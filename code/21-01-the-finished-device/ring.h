#ifndef RING_H
#define RING_H

#include <stdbool.h>
#include <stdint.h>

enum { RING_SIZE = 64 };                /* must be a power of two */

/**
 * Characters on their way from the interrupt to the main program.
 * Begin with {0}. Exactly one side puts in, and exactly one takes out.
 * Then no lock is needed, because each counter is changed by one side only.
 */
struct ring {
    volatile char data[RING_SIZE];
    volatile uint32_t in;               /**< how many were ever put in */
    volatile uint32_t out;              /**< how many were ever taken out */
    volatile uint32_t lost;             /**< the ring was full */
};

/** @return false if the ring is full. Then c is lost, and counted. */
bool ring_put(struct ring *r, char c);

/** @return false if there is nothing. Then *c is unchanged. */
bool ring_take(struct ring *r, char *c);

#endif
