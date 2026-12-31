#ifndef RESTART_H
#define RESTART_H

#include <stdint.h>

/* A note that survives a restart. It lies above the end of the RAM that the
   linker scripts give to the programs, so nobody clears it. */
#define NOTE (*(volatile uint32_t *)0x20004FF0)
#define NOTE_STAY 0x59415453u                   /* "STAY" */

#define AIRCR (*(volatile uint32_t *)0xE000ED0C)

static inline void restart(void)
{
    __asm__ volatile ("dsb");
    AIRCR = 0x05FA0004;                         /* key, and the bit SYSRESETREQ */
    for (;;) {
        /* the reset comes in a moment */
    }
}

#endif
