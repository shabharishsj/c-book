#include "board.h"

enum { FLASHES = 5, FLASH_MS = 100, PAUSE_MS = 500 };

int main(void)
{
    for (;;) {
        LEDS |= LED1;
        for (int i = 0; i < FLASHES; i++) {
            LEDS |= LED0;
            wait_ms(FLASH_MS);
            LEDS &= ~LED0;
            wait_ms(FLASH_MS);
        }
        LEDS &= ~LED1;
        wait_ms(PAUSE_MS);
    }
}
