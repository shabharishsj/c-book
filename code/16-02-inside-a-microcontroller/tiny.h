#ifndef TINY_H
#define TINY_H

#include <stdint.h>

/* The memory map of the chip Tiny. */
#define CLOCK_ENABLE 0x40021018u        /* one bit for each peripheral */
#define PORT_A 0x40010800u              /* 8 pins */
#define PORT_B 0x40010C00u

enum { CLOCK_PORT_A = 1u << 2, CLOCK_PORT_B = 1u << 3 };

/* Registers of a port, as distances from its beginning. One bit for each pin. */
enum {
    DIRECTION = 0x00,                   /* 1: output, 0: input */
    OUTPUT = 0x04,
    INPUT = 0x08                        /* only for reading */
};

void write_register(uint32_t address, uint32_t value);
uint32_t read_register(uint32_t address);

/* What one could measure at the pins: H high, L low, - input. */
void show_pins(const char *title);

#endif
