#ifndef STORE_H
#define STORE_H

#include <stdbool.h>
#include <stdint.h>

/* The value that was saved last. false: there is none yet. */
bool store_load(uint32_t *value);

/* Does nothing if this value is already there. */
void store_save(uint32_t value);

#endif
