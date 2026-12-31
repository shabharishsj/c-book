#ifndef BOARD_H
#define BOARD_H

#include <stddef.h>
#include <stdint.h>

/* A serial port */
struct uart {
    volatile uint32_t data;             /* rw: reading takes out a byte */
    volatile uint32_t state;            /* bit 0: sender full, 1: byte received */
    volatile uint32_t control;          /* bit 0: sender on, 1: receiver on */
    volatile uint32_t flags;            /* w1c */
    volatile uint32_t divider;          /* clock / speed, at least 16 */
};

#define UART0 ((struct uart *)0x40004000)
#define UART1 ((struct uart *)0x40005000)
#define UART2 ((struct uart *)0x40006000)

enum { UART_FULL = 1u << 0, UART_RECEIVED = 1u << 1 };          /* state */
enum { UART_SENDER = 1u << 0, UART_RECEIVER = 1u << 1 };        /* control */

/* LEDs, buttons and counters */
struct panel {
    volatile uint32_t leds;             /* 0x00 */
    uint32_t reserved1;                 /* 0x04 */
    const volatile uint32_t buttons;    /* 0x08, r */
    uint32_t reserved2;                 /* 0x0C */
    volatile uint32_t clock_1hz;        /* 0x10 */
    volatile uint32_t clock_100hz;      /* 0x14 */
    volatile uint32_t counter;          /* 0x18 */
    volatile uint32_t prescaler;        /* 0x1C */
};

#define PANEL ((struct panel *)0x40028000)

/* The compiler checks the places. A wrong one is an error, not a riddle. */
_Static_assert(offsetof(struct uart, divider) == 0x10, "struct uart");
_Static_assert(offsetof(struct panel, prescaler) == 0x1C, "struct panel");

#endif
