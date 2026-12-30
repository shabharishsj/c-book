#ifndef TANK_H
#define TANK_H

#include <stdbool.h>

struct tank {
    int litres;
    int capacity;
};

/* Adds litres. Returns false, and changes nothing, if there is not enough room. */
bool tank_fill(struct tank *t, int litres);

/* How full is it, from 0 to 100? */
int tank_percent(const struct tank *t);

#endif
