#ifndef JOBS_H
#define JOBS_H

#include <stddef.h>
#include <stdint.h>

struct job {
    void (*run)(void);
    uint32_t period;                    /* in ms */
    uint32_t last;                      /* when it was due for the last time */
};

/* Runs every job that is due, once. Returns how many. */
int jobs_round(struct job *jobs, size_t count, uint32_t now);

#endif
