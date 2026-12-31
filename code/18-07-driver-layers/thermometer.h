#ifndef THERMOMETER_H
#define THERMOMETER_H

#include "bus.h"

/* A TMP105, or one that is compatible with it. */
struct thermometer {
    const struct bus *bus;
    uint8_t address;
};

/* In tenths of a degree. false: it does not answer. */
bool thermometer_read(const struct thermometer *t, int *tenths);

#endif
