#include "board.h"

static void beat(void)
{
    LEDS |= LED0;
    wait_ms(100);
    LEDS &= ~LED0;
}

int main(void)
{
    LEDS |= LED1;
    for (;;) {
        beat();
        wait_ms(100);
        beat();
        wait_ms(700);
    }
}
