#include "timer.h"

struct dualtimer {
    volatile uint32_t load;
    const volatile uint32_t value;
    volatile uint32_t control;
    volatile uint32_t clear;            /* write only */
};

#define DUALTIMER ((struct dualtimer *)0x40002000)
#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)

enum { CLOCK = 25000000, DUALTIMER_NUMBER = 10 };
enum { INTERRUPT = 1u << 5, PERIODIC = 1u << 6, ON = 1u << 7 };

bool timer_start(uint32_t per_second)
{
    struct timer_setting s = {0};

    if (!timer_calculate(CLOCK, per_second, &s)) {
        return false;
    }

    uint32_t divide = s.prescaler == 1 ? 0u : s.prescaler == 16 ? 1u : 2u;

    DUALTIMER->control = 0;                     /* off while we change it */
    DUALTIMER->load = s.reload;
    DUALTIMER->clear = 1;                       /* an old flag */
    NVIC_ISER = 1u << DUALTIMER_NUMBER;
    DUALTIMER->control = divide << 2 | INTERRUPT | PERIODIC | ON;
    return true;
}

void timer_done(void)
{
    DUALTIMER->clear = 1;
}
