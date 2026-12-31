#include "say.h"

__attribute__((used)) static void report(uint32_t old)
{
    say(old < 0x20000000 + 32 ? "stack overflow!\n" : "another fault\n");
    stop();
}

/* Takes the place of the fault handler from say.c. */
__attribute__((naked)) void loud_fault(void);
__attribute__((naked)) void loud_fault(void)
{
    __asm__ volatile ("mrs r0, msp\n\t"
                      "ldr r1, =stack_top\n\t"
                      "msr msp, r1\n\t"
                      "b report");
}

__attribute__((noinline)) static uint32_t deep(uint32_t n)
{
    volatile uint32_t room[16];

    room[0] = n;
    return n == 0 ? 0 : deep(n - 1) + room[0];
}

int main(void)
{
    volatile uint32_t depth = 5;

    say_number("sum with depth 5:", deep(depth));
    depth = 50;
    say_number("sum with depth 50:", deep(depth));      /* needs over 3000 bytes */
    return 0;
}
