#include "timer.h"

enum { LARGEST = 65536 };

bool timer_calculate(uint32_t clock, uint32_t per_second, struct timer_setting *s)
{
    if (per_second == 0) {
        return false;
    }
    for (uint32_t prescaler = 1; prescaler <= 256; prescaler *= 16) {
        uint32_t beats = (clock / prescaler + per_second / 2) / per_second;

        if (beats >= 1 && beats <= LARGEST) {
            s->prescaler = prescaler;
            s->reload = beats - 1;
            return true;
        }
    }
    return false;
}
