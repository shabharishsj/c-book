#include "uart.h"

struct uart {
    volatile uint32_t data;
    volatile uint32_t state;
    volatile uint32_t control;
    volatile uint32_t interrupts;
    volatile uint32_t divider;
};

#define UART0 ((struct uart *)0x40004000)

enum { FULL = 1u << 0, ARRIVED = 1u << 1, OVERRUN = 1u << 3 };
enum { SENDER_ON = 1u << 0, RECEIVER_ON = 1u << 1 };
enum { SMALLEST = 16, PERCENT = 2 };

extern uint32_t now_ms(void);                   /* from the program */

bool uart_start(uint32_t clock, uint32_t baud)
{
    uint32_t divider = baud == 0 ? 0 : (clock + baud / 2) / baud;
    uint32_t real = 0;
    uint32_t error = 0;

    if (divider < SMALLEST) {
        return false;
    }
    real = clock / divider;
    error = real > baud ? real - baud : baud - real;
    if (error > baud / 100 * PERCENT) {
        return false;
    }
    UART0->control = 0;
    UART0->divider = divider;
    UART0->control = SENDER_ON | RECEIVER_ON;
    return true;
}

void uart_write(const char *text, size_t length)
{
    for (size_t i = 0; i < length; i++) {
        while (UART0->state & FULL) {
            /* the UART sends by itself: at most one character long */
        }
        UART0->data = (unsigned char)text[i];
    }
}

enum uart_result uart_read(char *c, uint32_t milliseconds)
{
    uint32_t start = now_ms();

    while ((UART0->state & ARRIVED) == 0) {
        if (now_ms() - start >= milliseconds) {
            return UART_TIMEOUT;
        }
    }

    bool lost = (UART0->state & OVERRUN) != 0;

    if (lost) {
        UART0->state = OVERRUN;                 /* write 1 to clear */
    }
    *c = (char)UART0->data;
    return lost ? UART_OVERRUN : UART_OK;
}
