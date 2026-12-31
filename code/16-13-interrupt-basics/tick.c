#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;         /* milliseconds since the start */

/* The interrupt handler. Only the hardware calls it. */
void systick(void);
void systick(void)
{
    ticks++;
}

int main(void)
{
    systick_start(1000);
    for (uint32_t second = 1; second <= 3; second++) {
        while (ticks < second * 1000) {
            /* wait */
        }
        say_number("seconds:", second);
    }
    return 0;
}
