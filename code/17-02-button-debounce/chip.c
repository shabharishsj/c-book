#include "button.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

/* From this moment on (in ms), the wire has the other level. */
static const uint16_t changes[] = {50, 52, 53, 57, 58, 200, 203, 204};

static bool raw_at(uint32_t ms)
{
    bool down = false;

    for (unsigned int i = 0; i < sizeof changes / sizeof changes[0]; i++) {
        if (ms >= changes[i]) {
            down = !down;
        }
    }
    return down;
}

int main(void)
{
    struct button button = {0};
    uint32_t last = 0;

    systick_start(1000);
    while (last < 300) {
        if (ticks == last) {
            continue;                           /* here, one could sleep */
        }
        last++;

        enum button_event e = button_update(&button, raw_at(last));

        if (e == BUTTON_PRESSED) {
            say_number("pressed at", last);
        } else if (e == BUTTON_RELEASED) {
            say_number("released at", last);
        }
    }
    return 0;
}
