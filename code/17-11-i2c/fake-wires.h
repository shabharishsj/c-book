#ifndef FAKE_WIRES_H
#define FAKE_WIRES_H

/* A slave with address 0x20. It always answers 0xA5, 0xA6, ... */
extern int fake_slowness;       /* holds SCL for so many waits after each byte */
extern int fake_stuck_bits;     /* holds SDA until so many beats have come */

#endif
