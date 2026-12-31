#include "say.h"
#include "systick.h"

static volatile uint32_t seconds;
static volatile uint32_t tenths;

void systick(void);
void systick(void)
{
    tenths++;
    if (tenths == 10) {
        tenths = 0;
        seconds++;
    }
}

/* Both from the same moment. */
static uint32_t time_in_tenths(void)
{
    uint32_t locked = 0;

    __asm__ volatile ("mrs %0, primask\n\tcpsid i" : "=r" (locked) : : "memory");

    uint32_t s = seconds;
    uint32_t t = tenths;

    __asm__ volatile ("msr primask, %0" : : "r" (locked) : "memory");
    return s * 10 + t;
}

int main(void)
{
    uint32_t before = 0;
    uint32_t backwards = 0;

    systick_start(25000);
    while (seconds < 5000) {
        uint32_t now = time_in_tenths();

        if (now < before) {
            backwards++;
        }
        before = now;
    }
    SYSTICK_CONTROL = 0;
    say_number("time went backwards:", backwards);
    return 0;
}
