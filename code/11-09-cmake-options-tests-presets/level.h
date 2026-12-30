#ifndef LEVEL_H
#define LEVEL_H

#include <stdbool.h>

/* The level in percent, 0 to 100. Wrong arguments give -1. */
int level_percent(int litres, int size);

/* May the pump go on filling? */
bool pump_may_run(int percent, int limit);

#endif
