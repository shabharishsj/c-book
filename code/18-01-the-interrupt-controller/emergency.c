#include "nvic.h"
#include "say.h"

enum { EMERGENCY = 8, LOG = 9 };        /* we borrow the numbers of two timers */

void timer0(void);
void timer0(void)
{
    say("    MOTOR OFF\n");
}

void timer1(void);
void timer1(void)
{
    say("log: begin\n");
    nvic_trigger(EMERGENCY);            /* just now, somebody presses the button */
    say("log: half of it\n");
    say("log: end\n");
}

int main(void)
{
    nvic_priority(EMERGENCY, 200);      /* very important! BROKEN - do not copy */
    nvic_priority(LOG, 10);
    nvic_enable(EMERGENCY);
    nvic_enable(LOG);
    nvic_trigger(LOG);
    say("main goes on\n");
    return 0;
}
