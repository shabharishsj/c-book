#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

int main(void)
{
    uint32_t last_measure = 0;
    uint32_t last_display = 0;

    systick_start(1000);
    while (ticks < 1000) {
        uint32_t now = ticks;           /* one value for the whole round */

        if (now - last_measure >= 300) {
            last_measure += 300;
            say_number("measure at", now);
        }
        if (now - last_display >= 450) {
            last_display += 450;
            say_number("display at", now);
        }
    }
    return 0;
}
