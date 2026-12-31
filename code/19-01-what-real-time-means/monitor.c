#include "deadline.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;                 /* milliseconds */

void systick(void);
void systick(void)
{
    ticks++;
}

/* Plays a long job. */
static void work(uint32_t ms)
{
    uint32_t start = ticks;

    while (ticks - start < ms) {
        /* busy */
    }
}

int main(void)
{
    struct deadline valve = {.limit = 5};
    struct deadline display = {.limit = 200};
    uint32_t valve_due = 0;
    uint32_t display_due = 0;

    systick_start(1000);
    while (ticks < 1000) {
        if (ticks - valve_due < 0x80000000u) {          /* due, or already past */
            /* here, the valve would be checked */
            deadline_done(&valve, valve_due, ticks);
            valve_due += 10;
        }
        if (ticks - display_due < 0x80000000u) {
            work(30);
            deadline_done(&display, display_due, ticks);
            display_due += 200;
        }
    }
    say_number("valve: worst", valve.worst);
    say_number("       late", valve.late);
    say_number("display: worst", display.worst);
    say_number("         late", display.late);
    return 0;
}
