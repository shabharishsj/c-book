#ifndef RESTART_H
#define RESTART_H

#include <stdint.h>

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
