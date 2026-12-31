#include "board.h"

int main(void)
{
    LEDS = LED0;
    wait_ms(1000);
    LEDS = LED1;                /* wrong: LED 0 goes off */
    for (;;) {
        wait_ms(1000);
    }
}
