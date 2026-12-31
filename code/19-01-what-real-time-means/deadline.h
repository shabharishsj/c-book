#ifndef DEADLINE_H
#define DEADLINE_H

#include <stdint.h>

/* Watches one job. Set limit, and leave the others at 0. */
struct deadline {
    uint32_t limit;                     /* longest response time allowed */
    uint32_t worst;                     /* longest one so far */
    uint32_t late;                      /* so many times too late */
};

/* Call it when the job is finished. due: when it was due. */
static inline void deadline_done(struct deadline *d, uint32_t due, uint32_t now)
{
    uint32_t response = now - due;      /* also right after an overflow */

    if (response > d->worst) {
        d->worst = response;
    }
    if (response > d->limit) {
        d->late++;
    }
}

#endif
