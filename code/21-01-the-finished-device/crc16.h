#ifndef CRC16_H
#define CRC16_H

#include <stddef.h>
#include <stdint.h>

/* CRC-16/CCITT-FALSE: polynomial 0x1021, begins with 0xFFFF, highest bit first,
   nothing at the end. The check value for "123456789" is 0x29B1. */
enum { CRC16_START = 0xFFFF };

/* For a message in several pieces, pass on the result of the piece before. */
uint16_t crc16(uint16_t crc, const void *data, size_t size);

#endif
