#include <stdbool.h>
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

static uint32_t rounds_for_50_ticks(bool sleep)
{
    uint32_t rounds = 0;
    uint32_t start = ticks;

    while (ticks - start < 50) {
        rounds++;
        if (sleep) {
            __asm__ volatile ("wfi");
        }
    }
    return rounds;
}

int main(void)
{
    systick_start(1000);
    if (rounds_for_50_ticks(false) > 10000) {
        say("without sleeping: more than 10000 rounds\n");
    }
    say_number("with wfi:", rounds_for_50_ticks(true));
    return 0;
}
