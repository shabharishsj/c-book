#include "jobs.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t ms;
static uint32_t latest;                         /* the largest delay of control */

void systick(void);
void systick(void)
{
    ms++;
}

static void busy(uint32_t duration)             /* plays work */
{
    uint32_t start = ms;

    while (ms - start < duration) {
        /* the core is busy */
    }
}

static void control(void)                       /* every 10 ms */
{
    static uint32_t due = 10;
    uint32_t late = ms - due;

    if (late > latest) {
        latest = late;
    }
    due = ms / 10 * 10 + 10;                    /* the next full 10 ms */
}

#ifdef IN_PIECES
static void display(void)                       /* one of 8 lines, 5 ms each */
{
    static int line;

    busy(5);
    line = (line + 1) % 8;
}
enum { DISPLAY_PERIOD = 200 / 8 };
#else
static void display(void)                       /* all 8 lines at once */
{
    busy(40);
}
enum { DISPLAY_PERIOD = 200 };
#endif

int main(void)
{
    struct job jobs[] = {{control, 10, 0}, {display, DISPLAY_PERIOD, 0}};

    systick_start(1000);
    while (ms < 2000) {
        if (jobs_round(jobs, 2, ms) == 0) {
            __asm__ volatile ("wfi");
        }
    }
    say_number("control was late by at most (ms):", latest);
    return 0;
}
