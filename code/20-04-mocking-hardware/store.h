#ifndef STORE_H
#define STORE_H

#include <stdbool.h>

#define STORE_SLOTS 4

/* false if the slot does not exist, or if nothing was ever written there. */
bool store_read(int slot, int *value);
bool store_write(int slot, int value);

#endif
