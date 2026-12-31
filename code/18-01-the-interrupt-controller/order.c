#include "nvic.h"
#include "say.h"

void timer0(void);
void timer0(void)
{
    say("  8 (priority 64)\n");
}

void timer1(void);
void timer1(void)
{
    say("  9 (priority 32) begins\n");
    nvic_trigger(8);
    say("  9 ends\n");
}

void dualtimer(void);
void dualtimer(void)
{
    say("  10 (priority 64) begins\n");
    nvic_trigger(9);
    say("  10 ends\n");
}

int main(void)
{
    nvic_priority(8, 64);
    nvic_priority(9, 32);
    nvic_priority(10, 64);
    for (unsigned int i = 8; i <= 10; i++) {
        nvic_enable(i);
    }
    __asm__ volatile ("cpsid i");               /* lock all */
    nvic_trigger(10);
    nvic_trigger(8);
    say("8 and 10 are waiting\n");
    __asm__ volatile ("cpsie i");               /* unlock */
    say("main goes on\n");
    return 0;
}
