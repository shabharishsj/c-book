#ifndef WATCHDOG_H
#define WATCHDOG_H

#include <stdint.h>

/* From now on, watchdog_feed must be called at least every so many ms.
   Otherwise nmi() is called, and after the same time again, the chip restarts.
   At most 170000, because the counter has 32 bits, and our clock 25 MHz. */
void watchdog_start(uint32_t ms);
void watchdog_feed(void);

#endif
