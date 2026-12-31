#ifndef FAKE_BUS_H
#define FAKE_BUS_H

#include "bus.h"

enum { FAKE_REGISTERS = 256 };

/* One simulated chip with registers of one byte each, and a protocol of what
   has happened. The two bytes of the temperature are registers 0 and 1 here. */
struct fake_chip {
    uint8_t address;
    uint8_t registers[FAKE_REGISTERS];
    uint8_t pointer;                    /* the register that comes next */
    int exchanges;                      /* so many were tried */
    int fails_at;                       /* this one fails (1 is the first). 0: none */
};

/* The bus to which this chip is connected. */
struct bus fake_bus(struct fake_chip *chip);

#endif
