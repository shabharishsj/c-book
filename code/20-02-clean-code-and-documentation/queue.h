#ifndef QUEUE_H
#define QUEUE_H

/**
 * @file
 * @brief A small queue for measured values, without malloc.
 */

#include <stdbool.h>

#define QUEUE_SIZE 8

/** One queue. Set it to {0} before the first use. */
struct queue {
    int values[QUEUE_SIZE]; /**< tenths of a degree */
    int first;              /**< index of the oldest value */
    int count;              /**< how many are stored, 0 to QUEUE_SIZE */
};

/**
 * @brief Puts a value at the end.
 *
 * Never waits. Not safe if an interrupt uses the same queue: switch interrupts
 * off around the call.
 *
 * @param q      the queue, not NULL
 * @param value  temperature in tenths of a degree
 * @return true if there was room. If false, the value is lost and the queue unchanged.
 */
bool queue_put(struct queue *q, int value);

/**
 * @brief Takes the oldest value.
 *
 * @param      q      the queue, not NULL
 * @param[out] value  the value. Unchanged if the queue is empty.
 * @return true if there was a value
 * @see queue_put
 */
bool queue_take(struct queue *q, int *value);

#endif
