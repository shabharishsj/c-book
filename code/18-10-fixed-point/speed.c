#include "q16.h"
#include "say.h"

#define TIMER0_CONTROL (*(volatile uint32_t *)0x40000000)
#define TIMER0_VALUE   (*(volatile uint32_t *)0x40000004)
#define TIMER0_RELOAD  (*(volatile uint32_t *)0x40000008)

enum { ROUNDS = 10000 };

int main(void)
{
    volatile float f = 1.0f;
    volatile q16 q = Q16_ONE;
    uint32_t start = 0;
    uint32_t with_float = 0;
    uint32_t with_fixed = 0;

    TIMER0_RELOAD = 0xFFFFFFFF;
    TIMER0_VALUE = 0xFFFFFFFF;
    TIMER0_CONTROL = 1;
    start = TIMER0_VALUE;
    for (int i = 0; i < ROUNDS; i++) {
        f = f * 0.75f + 0.5f;
    }
    with_float = start - TIMER0_VALUE;
    start = TIMER0_VALUE;
    for (int i = 0; i < ROUNDS; i++) {
        q = q16_mul(q, Q16(0.75)) + Q16(0.5);
    }
    with_fixed = start - TIMER0_VALUE;
    say(with_float > 3 * with_fixed ? "float takes more than 3 times as long\n"
                                    : "no large difference\n");
    say_hex("the last value:", (uint32_t)q);
    return 0;
}
