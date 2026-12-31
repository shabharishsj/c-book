#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>

/** The highest allowed temperature, in tenths of a degree. */
enum { UPPER_MIN = 40, UPPER_MAX = 120, UPPER_NORMAL = 80 };

/** @return UPPER_NORMAL if nothing sensible is stored. */
int settings_load(void);

/**
 * @brief Stores the value, so that it survives a power failure at any moment.
 * @param upper  from UPPER_MIN to UPPER_MAX
 * @return false if the memory does not answer. Then the old value is still there.
 */
bool settings_save(int upper);

#endif
