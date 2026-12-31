#include <stdint.h>
#include "wires.h"

#define LET_GO (*(volatile uint32_t *)0x4002A000)       /* reading: the level of SDA */
#define PULL   (*(volatile uint32_t *)0x4002A004)

enum { SCL = 1u << 0, SDA = 1u << 1 };

void scl(bool high)
{
    *(high ? &LET_GO : &PULL) = SCL;
}

void sda(bool high)
{
    *(high ? &LET_GO : &PULL) = SDA;
}

/* This board cannot see the real level of SCL. So nobody may hold it here. */
bool scl_is_high(void)
{
    return true;
}

bool sda_is_high(void)
{
    return (LET_GO & SDA) != 0;
}

void wires_wait(void)
{
    for (volatile int i = 0; i < 5; i++) {
        /* a few microseconds */
    }
}
