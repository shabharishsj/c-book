#include "restart.h"
#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;
static uint32_t started = 42;                   /* needs a correct startup code */

void systick(void);
void systick(void)
{
    ticks++;
}

int main(void)
{
    say_number("  app: running, started is", started);
    systick_start(1000);
    while (ticks < 100) {
        /* let some ticks come */
    }
    say("  app: 100 ticks have come\n");
    say("  app: an update, please\n");
    NOTE = NOTE_STAY;
    restart();
}
