#include "say.h"

#define TIMER_CONTROL (*(volatile uint32_t *)0x40000000)
#define TIMER_VALUE (*(volatile uint32_t *)0x40000004)
#define TIMER_RELOAD (*(volatile uint32_t *)0x40000008)
#define TIMER_FLAG (*(volatile uint32_t *)0x4000000C)

int main(void)
{
    TIMER_RELOAD = 2500000;                     /* 100 ms at 25 MHz */
    TIMER_VALUE = 2500000;
    TIMER_CONTROL = 1u << 0 | 1u << 3;          /* on, and report the end */
    say_hex("at the start ", TIMER_FLAG);
    while (TIMER_FLAG == 0) {
        /* wait until it has counted down to 0 */
    }
    TIMER_CONTROL = 0;
    say_hex("time is over ", TIMER_FLAG);
    TIMER_FLAG = 0;
    say_hex("after = 0    ", TIMER_FLAG);
    TIMER_FLAG = 1;
    say_hex("after = 1    ", TIMER_FLAG);
    return 0;
}
