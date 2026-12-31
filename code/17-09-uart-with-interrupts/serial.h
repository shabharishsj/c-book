#ifndef SERIAL_H
#define SERIAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void serial_start(uint32_t clock, uint32_t baud);

/* Puts the text into the ring, and returns at once. The return value says
   how many characters had room. */
size_t serial_write(const char *text, size_t length);

/* Takes out one received character. false: there is none. */
bool serial_read(char *c);

/* So many received characters were lost because the ring was full. */
uint32_t serial_lost(void);

/* Waits until everything has been handed over to the UART. */
void serial_flush(void);

#endif
