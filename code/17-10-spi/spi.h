#ifndef SPI_H
#define SPI_H

#include <stdint.h>

/* mode: 0 to 3. */
void spi_start(unsigned int mode, uint32_t divider);

/* Sends a byte, and returns the one that has come in at the same time. */
uint8_t spi_exchange(uint8_t out);

#endif
