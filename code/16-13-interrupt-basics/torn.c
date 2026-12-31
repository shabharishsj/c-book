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

int main(void)
{
    uint32_t before = 0;
    uint32_t backwards = 0;

    systick_start(25000);               /* much too fast, so that we see it soon */
    while (seconds < 5000) {
        uint32_t s = seconds;
        uint32_t t = tenths;            /* BROKEN - do not copy */
        uint32_t now = s * 10 + t;

        if (now < before) {
            backwards++;
        }
        before = now;
    }
    SYSTICK_CONTROL = 0;
    say_number("time went backwards:", backwards);
    return 0;
}
