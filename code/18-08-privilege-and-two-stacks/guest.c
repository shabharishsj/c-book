#include "say.h"
#include "services.h"
#include "systick.h"

volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

int main(void)
{
    uint32_t start = 0;

    systick_start(1000);
    __asm__ volatile ("msr control, %0\n\tisb" : : "r" (1) : "memory");
    start = service_ticks();
    while (service_ticks() - start < 5) {
        /* wait 5 ms */
    }
    say("5 ticks later\n");
    say_number("pattern 3:", service_leds(3));
    say_number("pattern 9:", service_leds(9));
    __asm__ volatile ("svc 77");
    return 0;
}
