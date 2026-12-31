#include "say.h"
#include "systick.h"

static volatile uint32_t both;                  /* main and the handler */
static volatile uint32_t only_handler;

void systick(void);
void systick(void)
{
    both++;
    only_handler++;
}

int main(void)
{
    const uint32_t rounds = 200000;

    systick_start(25000);
    for (uint32_t i = 0; i < rounds; i++) {
        both++;                                 /* BROKEN - do not copy */
    }
    SYSTICK_CONTROL = 0;
    say(both == rounds + only_handler ? "nothing is missing\n" : "something is missing\n");
    say_number("handler calls:", only_handler);
    say_number("missing:", rounds + only_handler - both);
    return 0;
}
