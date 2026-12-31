#ifndef SPI_H
#define SPI_H

#include <stdint.h>

void spi_select(void);
void spi_send(uint8_t byte);
void spi_release(void);

#endif
