#include "say.h"
#include "systick.h"

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

/* Waits for a while, without needing the ticks. */
static void pause(void)
{
    for (volatile uint32_t i = 0; i < 100000; i++) {
        /* only time passes */
    }
}

static void display(uint32_t *place)
{
    *place = 0;                         /* the new content of the screen */
}

int main(void)
{
    uint32_t before = 0;

    systick_start(1000);
    pause();
    say(ticks > 0 ? "the motor control is running\n" : "it stands still\n");
    display((uint32_t *)0xE000E010);    /* BROKEN: a wrong address */
    before = ticks;
    pause();
    say(ticks > before ? "the motor control is running\n" : "it stands still\n");
    return 0;
}
