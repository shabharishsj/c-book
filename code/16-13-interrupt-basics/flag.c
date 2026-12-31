#include <stdbool.h>
#include "say.h"
#include "systick.h"

static volatile bool time_to_measure;

void systick(void);
void systick(void)
{
    time_to_measure = true;
}

int main(void)
{
    int measured = 0;

    systick_start(10);                  /* ten times per second */
    while (measured < 5) {
        if (time_to_measure) {
            time_to_measure = false;    /* first back to false ... */
            measured++;                 /* ... then work */
            say_number("measuring:", (uint32_t)measured);
        }
        /* here, there is time for the display and everything else */
    }
    return 0;
}
