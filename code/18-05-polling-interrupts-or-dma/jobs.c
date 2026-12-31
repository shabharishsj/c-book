#include "jobs.h"

int jobs_round(struct job *jobs, size_t count, uint32_t now)
{
    int runs = 0;

    for (size_t i = 0; i < count; i++) {
        struct job *j = &jobs[i];

        if (now - j->last < j->period) {
            continue;
        }
        j->last += j->period;
        if (now - j->last >= j->period) {
            j->last = now;              /* far behind: do not catch up */
        }
        j->run();
        runs++;
    }
    return runs;
}
