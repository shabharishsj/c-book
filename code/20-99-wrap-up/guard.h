#ifndef GUARD_H
#define GUARD_H

#include <stdbool.h>

/* Notices if heating has no effect: a thermometer that has fallen off the wall,
   an open window, or a radiator that stays cold. It knows no pins and no clock. */

enum {
    GUARD_MINUTES = 240,        /* so long without any effect: that is too long */
    GUARD_RISE = 5              /* tenths of a degree that count as an effect */
};

/* Begin with {0}. */
struct guard {
    int minutes;                /* since the last effect. 0: not heating */
    int from;                   /* the temperature at that time, in tenths */
    bool tripped;               /* stays true until guard_reset */
};

/**
 * @brief Call this once per minute.
 *
 * @param g        the guard, not NULL
 * @param heating  is the heating on?
 * @param room     in tenths of a degree
 * @return true if the guard has tripped with exactly this call
 */
bool guard_minute(struct guard *g, bool heating, int room);

/** Somebody has looked at it. */
void guard_reset(struct guard *g);

#endif
