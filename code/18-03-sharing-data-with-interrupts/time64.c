#include "say.h"
#include "systick.h"

static volatile uint32_t high;                  /* together, a number with 64 bits */
static volatile uint32_t low = 0u - 2000;       /* for the test: low overflows soon */

void systick(void);
void systick(void)
{
    low++;
    if (low == 0) {
        high++;
    }
}

static uint64_t now(void)
{
    uint32_t h = 0;
    uint32_t l = 0;

    do {
        h = high;
        l = low;
    } while (h != high);                        /* it has changed: once more */
    return (uint64_t)h << 32 | l;
}

int main(void)
{
    uint64_t before = 0;
    uint32_t backwards = 0;

    systick_start(100000);
    while (now() < (1ull << 32) + 2000) {
        uint64_t t = now();

        backwards += t < before;
        before = t;
    }
    SYSTICK_CONTROL = 0;
    say_number("time went backwards:", backwards);
    return 0;
}
