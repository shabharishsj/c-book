#ifndef CHIP_BUS_H
#define CHIP_BUS_H

#include "bus.h"

/* The I2C bus of the board. Call chip_bus_start once before using it. */
extern const struct bus chip_bus;

void chip_bus_start(void);

#endif
