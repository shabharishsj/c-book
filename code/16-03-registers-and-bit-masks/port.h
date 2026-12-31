#ifndef PORT_H
#define PORT_H

#include <stdint.h>

/* CONTROL of the serial port */
#define PORT_ON             (1u << 0)
#define PORT_SEND           (1u << 1)
#define PORT_RECEIVE        (1u << 2)

#define PORT_PARITY_POS     4
#define PORT_PARITY_MASK    (3u << PORT_PARITY_POS)
#define PORT_PARITY_NONE    (0u << PORT_PARITY_POS)
#define PORT_PARITY_EVEN    (2u << PORT_PARITY_POS)
#define PORT_PARITY_ODD     (3u << PORT_PARITY_POS)

#define PORT_STOP_TWO       (1u << 6)

#define PORT_DIVIDER_POS    16
#define PORT_DIVIDER_MASK   (0xFFFu << PORT_DIVIDER_POS)

/* The number in a field. */
static inline uint32_t get_field(uint32_t reg, uint32_t mask, unsigned int pos)
{
    return (reg & mask) >> pos;
}

/* reg with a new number in one field. All other bits stay as they are. */
static inline uint32_t with_field(uint32_t reg, uint32_t mask, unsigned int pos,
                                  uint32_t value)
{
    return (reg & ~mask) | ((value << pos) & mask);
}

#endif
