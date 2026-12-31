#include "alive.h"

enum { ALL = (1u << ALIVE_JOBS) - 1 };

static unsigned int reported;

void alive_report(enum alive_job job)
{
    reported |= 1u << job;
}

bool alive_all(void)
{
    if (reported != ALL) {
        return false;
    }
    reported = 0;                               /* now everybody once more */
    return true;
}

unsigned int alive_missing(void)
{
    return ALL & ~reported;
}
