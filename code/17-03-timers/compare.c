#include "say.h"
#include "systick.h"
#include "timer.h"

static volatile uint32_t ms;
static volatile uint32_t rounds;

void systick(void);
void systick(void)
{
    ms++;
}

void dualtimer(void);
void dualtimer(void)
{
    timer_done();                               /* first delete the flag */
    rounds++;
}

int main(void)
{
    const uint32_t wishes[] = {100, 50, 1000};

    systick_start(1000);
    for (unsigned int i = 0; i < 3; i++) {
        uint32_t start = 0;
        uint32_t before = 0;

        if (!timer_start(wishes[i])) {
            say("not possible\n");
            continue;
        }
        start = ms;
        before = rounds;
        while (ms - start <= 1000) {
            /* wait for a second */
        }
        say_number("wished", wishes[i]);
        say_number("counted", rounds - before);
    }
    return 0;
}
