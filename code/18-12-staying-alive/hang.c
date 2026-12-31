#include "say.h"
#include "systick.h"
#include "watchdog.h"

enum { VALID = 0x600DDA7A };                    /* "good data" */

/* Not cleared at the start. Survives a reset, but not a power failure. */
static struct note {
    uint32_t valid;
    uint32_t starts;
    uint32_t warnings;
    uint32_t round;                             /* here we were at the end */
} note __attribute__((section(".noinit")));

static volatile uint32_t ms;

void systick(void);
void systick(void)
{
    ms++;
}

/* The last chance to write something down. */
void nmi(void);
void nmi(void)
{
    note.warnings++;
    for (;;) {
        /* do not go on: the reset is coming */
    }
}

static void wait_ms(uint32_t duration)
{
    uint32_t start = ms;

    while (ms - start < duration) {
        /* plays work */
    }
}

int main(void)
{
    if (note.valid != VALID) {                  /* the power was off */
        note = (struct note){.valid = VALID};
    }
    note.starts++;
    say_number("start number", note.starts);
    if (note.warnings > 0) {
        say_number("  the watchdog had to restart us in round", note.round);
        return 0;                               /* the end of the experiment */
    }
    systick_start(1000);
    watchdog_start(100);
    for (uint32_t round = 1;; round++) {
        note.round = round;
        watchdog_feed();
        wait_ms(20);
        say_number("  round", round);
        if (round == 3) {
            for (;;) {
                /* BROKEN on purpose: a loop without an end */
            }
        }
    }
}
