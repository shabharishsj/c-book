#include "critical.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t both;
static volatile uint32_t only_handler;

void systick(void);
void systick(void)
{
    both++;                                     /* main cannot interrupt us */
    only_handler++;
}

int main(void)
{
    const uint32_t rounds = 200000;

    systick_start(25000);
    for (uint32_t i = 0; i < rounds; i++) {
        uint32_t before = critical_begin();

        both++;
        critical_end(before);
    }
    SYSTICK_CONTROL = 0;
    say_number("missing:", rounds + only_handler - both);
    return 0;
}
