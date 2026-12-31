#include "board.h"

int main(void)
{
    for (;;) {
        LEDS = LED0;
        wait_ms(500);
        LEDS = 0;
        wait_ms(500);
    }
}
