#include "say.h"
#include "spi.h"

int main(void)
{
    uint32_t wrong = 0;

    spi_start(0, 10);                           /* 25 MHz / 10 = 2.5 MHz */
    for (uint32_t i = 0; i < 256; i++) {
        wrong += spi_exchange((uint8_t)i) != i;
    }
    say_number("wrong bytes:", wrong);
    return 0;
}
