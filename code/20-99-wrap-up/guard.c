#include "guard.h"

bool guard_minute(struct guard *g, bool heating, int room)
{
    if (!heating) {
        g->minutes = 0;
        return false;
    }
    if (g->minutes == 0 || room >= g->from + GUARD_RISE) {
        g->from = room;                         /* it has an effect: begin again */
        g->minutes = 1;
        return false;
    }
    g->minutes++;
    if (g->minutes <= GUARD_MINUTES || g->tripped) {
        return false;
    }
    g->tripped = true;
    return true;
}

void guard_reset(struct guard *g)
{
    *g = (struct guard){0};
}
