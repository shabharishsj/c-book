#ifndef BCD_H
#define BCD_H

#include <stdint.h>

/* 0x59 becomes 59. */
static inline unsigned int from_bcd(uint32_t bcd)
{
    return (bcd >> 4 & 0xFu) * 10 + (bcd & 0xFu);
}

/* 59 becomes 0x59. Only for 0 to 99. */
static inline uint32_t to_bcd(unsigned int n)
{
    return n / 10 << 4 | n % 10;
}

#endif
