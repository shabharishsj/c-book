#ifndef SPI_MOCK_H
#define SPI_MOCK_H

#include "spi.h"

/* The expected conversation, for example "S 06 R".
   S: select, R: release, two hex digits: this byte is sent. */
void spi_expect(const char *conversation);

/* At the end: was everything as expected? If not, prints both conversations.
   Returns 1 if it was right, and otherwise 0. */
int spi_verify(void);

#endif
