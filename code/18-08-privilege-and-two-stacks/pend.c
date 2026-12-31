#include "say.h"

#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)
#define NVIC_ISPR (*(volatile uint32_t *)0xE000E200)
#define ICSR (*(volatile uint32_t *)0xE000ED04)
#define PENDSV_PRIORITY (*(volatile uint8_t *)0xE000ED22)

enum { PENDSV_SET = 1u << 28 };

void timer0(void);
void timer0(void)
{
    say("timer0 begins\n");
    ICSR = PENDSV_SET;                  /* "later, please" */
    NVIC_ISPR = 1u << 9;                /* another interrupt reports meanwhile */
    say("timer0 ends\n");
}

void timer1(void);
void timer1(void)
{
    say("timer1\n");
}

void pendsv(void);
void pendsv(void)
{
    say("pendsv: all others are finished\n");
}

int main(void)
{
    PENDSV_PRIORITY = 255;
    NVIC_ISER = 3u << 8;
    NVIC_ISPR = 1u << 8;
    __asm__ volatile ("dsb\n\tisb");
    say("main\n");
    return 0;
}
