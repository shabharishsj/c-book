#include "watchdog.h"

struct watchdog {
    volatile uint32_t load;
    const volatile uint32_t value;
    volatile uint32_t control;
    volatile uint32_t clear;                    /* write only */
    uint32_t reserved[764];                     /* up to offset 0xC00 */
    volatile uint32_t lock;
};

_Static_assert(sizeof(struct watchdog) == 0xC04, "the lock is at 0xC00");

#define WATCHDOG ((struct watchdog *)0x40008000)

enum { CYCLES_PER_MS = 25000, KEY = 0x1ACCE551, COUNT_AND_WARN = 1u << 0, RESET = 1u << 1 };

void watchdog_start(uint32_t ms)
{
    WATCHDOG->lock = KEY;
    WATCHDOG->load = ms * CYCLES_PER_MS;
    WATCHDOG->control = COUNT_AND_WARN | RESET;
    WATCHDOG->lock = 0;
}

void watchdog_feed(void)
{
    WATCHDOG->lock = KEY;
    WATCHDOG->clear = 1;
    WATCHDOG->lock = 0;
}
