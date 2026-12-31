#include "spi.h"

struct pl022 {
    volatile uint32_t cr0;
    volatile uint32_t cr1;
    volatile uint32_t data;
    volatile uint32_t state;
    volatile uint32_t prescale;
};

#define SPI0 ((struct pl022 *)0x40020000)

enum { EIGHT_BITS = 7, LOOPBACK = 1u << 0, ON = 1u << 1, ARRIVED = 1u << 2 };

void spi_start(unsigned int mode, uint32_t divider)
{
    uint32_t cpol = mode >> 1 & 1u;
    uint32_t cpha = mode & 1u;

    SPI0->cr1 = 0;                              /* off while we change it */
    SPI0->prescale = divider;
    SPI0->cr0 = cpha << 7 | cpol << 6 | EIGHT_BITS;
    SPI0->cr1 = LOOPBACK | ON;                  /* only for this experiment */
}

uint8_t spi_exchange(uint8_t out)
{
    SPI0->data = out;
    while ((SPI0->state & ARRIVED) == 0) {
        /* 8 beats, which we make ourselves: this always ends */
    }
    return (uint8_t)SPI0->data;
}
