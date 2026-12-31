#include "board.h"

int main(void)
{
    LEDS = LED1;
    for (;;) {
        wait_ms(200);
        LEDS ^= LED0;
        wait_ms(300);
        LEDS ^= LED0 | LED1;
    }
}
