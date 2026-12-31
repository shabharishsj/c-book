#include "say.h"
#include "stack.h"
#include "systick.h"

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    volatile uint32_t room[50];                 /* a handler that needs a lot */

    room[0] = ticks;
    ticks = room[0] + 1;
}

__attribute__((noinline)) static void rare_command(void)
{
    volatile uint8_t text[600];

    text[0] = 1;
    (void)text[0];
}

static void show(const char *when, uint32_t before)
{
    say(when);
    say_number(" used", (before - stack_never_used()) / 100 * 100);
}

int main(void)
{
    uint32_t before = 0;

    stack_paint();
    before = stack_never_used();
    show("at the start:", before);
    systick_start(1000);
    while (ticks < 20) {
        /* some interrupts come */
    }
    show("with interrupts:", before);
    rare_command();
    show("after a rare command:", before);
    return 0;
}
