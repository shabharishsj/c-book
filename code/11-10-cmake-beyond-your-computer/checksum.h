#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <stddef.h>
#include <stdint.h>

/* The lowest 8 bits of the sum of all bytes. */
uint8_t checksum(const uint8_t *bytes, size_t count);

#endif
