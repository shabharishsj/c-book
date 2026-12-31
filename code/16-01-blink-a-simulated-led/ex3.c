#include "board.h"

int main(void)
{
    LEDS = LED0;
    for (;;) {
        wait_ms(500);
        LEDS |= LED1;
        LEDS &= ~LED0;
        wait_ms(500);
        LEDS |= LED0;
        LEDS &= ~LED1;
    }
}
