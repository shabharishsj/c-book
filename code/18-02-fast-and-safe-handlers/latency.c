#include "critical.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;
static volatile uint32_t longest;               /* in cycles */

void systick(void);
void systick(void)
{
    uint32_t late = SYSTICK_LOAD - SYSTICK_VALUE;       /* first of all */

    ticks++;
    if (late > longest) {
        longest = late;
    }
}

/* Waits so many cycles, by looking at SysTick. It counts down, and after 0
   it begins again at LOAD. In this case, now is larger than before. */
static void work(uint32_t cycles)
{
    uint32_t before = SYSTICK_VALUE;
    uint32_t done = 0;

    while (done < cycles) {
        uint32_t now = SYSTICK_VALUE;

        done += before >= now ? before - now : before + SYSTICK_LOAD + 1 - now;
        before = now;
    }
}

static uint32_t longest_in_us(uint32_t locked_us)
{
    uint32_t start = ticks;

    longest = 0;
    while (ticks - start < 100) {
        uint32_t state = critical_begin();

        work(locked_us * 25);                   /* 25 cycles per microsecond */
        critical_end(state);
        work(700);                              /* not locked */
    }
    return longest / 25;
}

int main(void)
{
    const uint32_t locked[] = {1, 50, 200};

    systick_start(1000);
    for (unsigned int i = 0; i < 3; i++) {
        uint32_t us = longest_in_us(locked[i]);

        say_number("locked for so many microseconds:", locked[i]);
        say(us + 10 >= locked[i] && us < locked[i] + 10 ? "  longest latency: about the same\n"
                                                        : "  longest latency: different\n");
    }
    return 0;
}
