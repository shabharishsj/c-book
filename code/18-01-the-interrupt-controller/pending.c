#include "nvic.h"
#include "say.h"

enum { NUMBER = 8 };

static volatile uint32_t runs;

void timer0(void);
void timer0(void)
{
    runs++;
}

static void show(const char *when)
{
    say(when);
    say(NVIC_ISPR[NUMBER / 32] >> NUMBER % 32 & 1u ? "pending, " : "not pending, ");
    say_number("runs", runs);
}

int main(void)
{
    show("at the beginning: ");
    nvic_trigger(NUMBER);
    nvic_trigger(NUMBER);
    nvic_trigger(NUMBER);
    show("reported 3 times: ");
    nvic_enable(NUMBER);
    show("permitted:        ");
    nvic_disable(NUMBER);
    nvic_trigger(NUMBER);
    nvic_forget(NUMBER);
    nvic_enable(NUMBER);
    show("forgotten:        ");
    return 0;
}
