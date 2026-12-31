#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

#ifdef __arm__                          /* the real address on the board */
#define LEDS (*(volatile uint32_t *)0x40028000)
#else                                   /* on the PC: an ordinary variable */
extern volatile uint32_t simulated_leds;
#define LEDS simulated_leds
#endif

/* Bit 0: LED 0. Bit 1: LED 1. */
enum { LED0 = 1u << 0, LED1 = 1u << 1 };

void wait_ms(int ms);

#endif
