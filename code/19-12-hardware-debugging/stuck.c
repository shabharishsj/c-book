#include <stdbool.h>

#include "say.h"

#define TIMER_CONTROL (*(volatile uint32_t *)0x40000000)
#define TIMER_VALUE   (*(volatile uint32_t *)0x40000004)
#define TIMER_RELOAD  (*(volatile uint32_t *)0x40000008)
#define TIMER_FLAG    (*(volatile uint32_t *)0x4000000C)

static volatile bool measured;

void timer0(void);
void timer0(void)
{
    TIMER_FLAG = 1;                             /* delete the flag */
    measured = true;
}

static void wait_for_sensor(void)
{
    while (!measured) {
        /* wait */
    }
}

int main(void)
{
    TIMER_RELOAD = 25000 - 1;                   /* one millisecond */
    TIMER_VALUE = 25000 - 1;
    TIMER_CONTROL = 9;                          /* on, with interrupt */
    say("waiting for the sensor\n");
    wait_for_sensor();
    say("the sensor is ready\n");
    return 0;
}
