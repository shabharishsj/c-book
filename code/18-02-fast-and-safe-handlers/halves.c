#include "say.h"

#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)
#define NVIC_ISPR (*(volatile uint32_t *)0xE000E200)
#define NVIC_IPR ((volatile uint8_t *)0xE000E400)

enum { SENSOR = 8, CALCULATE = 9 };             /* 9 is triggered only by us */

static volatile uint32_t sample;

/* The upper half: short, important. */
void timer0(void);
void timer0(void)
{
    static uint32_t next = 100;

    sample = next;
    next += 100;
    say("sensor: stored\n");
    NVIC_ISPR = 1u << CALCULATE;
}

/* The lower half: long, may be interrupted by all others. */
void timer1(void);
void timer1(void)
{
    say("  calculation begins\n");
    if (sample == 100) {
        NVIC_ISPR = 1u << SENSOR;               /* the next value comes already */
    }
    say("  calculation ends\n");
}

int main(void)
{
    NVIC_IPR[SENSOR] = 64;
    NVIC_IPR[CALCULATE] = 224;
    NVIC_ISER = 1u << SENSOR | 1u << CALCULATE;
    say("main draws ...\n");
    NVIC_ISPR = 1u << SENSOR;
    say("... and goes on drawing\n");
    return 0;
}
