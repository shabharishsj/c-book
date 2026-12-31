#ifndef UART_H
#define UART_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* false if the error of the baud rate would be more than 2 percent. */
bool uart_start(uint32_t clock, uint32_t baud);

/* Waits until everything is handed over to the UART. */
void uart_write(const char *text, size_t length);

enum uart_result { UART_OK, UART_TIMEOUT, UART_OVERRUN };

/* Waits for one character, at most so many milliseconds.
   UART_OVERRUN: *c is valid, but at least one before it was lost. */
enum uart_result uart_read(char *c, uint32_t milliseconds);

#endif
