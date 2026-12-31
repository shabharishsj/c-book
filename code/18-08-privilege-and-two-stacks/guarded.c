#include "say.h"
#include "systick.h"

#define FAULT_SWITCHES (*(volatile uint32_t *)0xE000ED24)

static volatile uint32_t ticks;

void systick(void);
void systick(void)
{
    ticks++;
}

static void give_up_privileges(void)
{
    __asm__ volatile ("msr control, %0\n\tisb" : : "r" (1) : "memory");
}

static void display(uint32_t *place)
{
    *place = 0;
}

int main(void)
{
    uint32_t start = 0;

    FAULT_SWITCHES |= 7u << 16;         /* bus, memory and usage faults separately */
    systick_start(1000);
    give_up_privileges();
    __asm__ volatile ("cpsid i");       /* ignored now */
    start = ticks;
    while (ticks - start < 10) {
        /* if the interrupts were locked, we would wait here for ever */
    }
    say("still ticking\n");
    display((uint32_t *)0xE000E010);    /* BROKEN: a wrong address */
    say("nobody gets here\n");
    return 0;
}
