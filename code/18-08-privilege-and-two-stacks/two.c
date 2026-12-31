#include "say.h"

#define NVIC_ISER (*(volatile uint32_t *)0xE000E100)
#define NVIC_ISPR (*(volatile uint32_t *)0xE000E200)

enum { WORDS = 128 };

/* The stack pointer must be divisible by 8. */
__attribute__((aligned(8))) static uint32_t task_stack[WORDS];

static void show_stack(const char *who)
{
    uint32_t here = (uint32_t)__builtin_frame_address(0);
    uint32_t begin = (uint32_t)task_stack;

    say(who);
    say(here >= begin && here < begin + sizeof task_stack ? "stack of the task\n"
                                                          : "main stack\n");
}

void timer0(void);
void timer0(void)
{
    show_stack("  handler: ");
}

__attribute__((noinline)) static void task(void)
{
    show_stack("task:      ");
    NVIC_ISPR = 1u << 8;                /* an interrupt comes */
    __asm__ volatile ("dsb\n\tisb");
    show_stack("task:      ");
}

__attribute__((naked, noinline)) static void run_with(uint32_t *top, void (*function)(void))
{
    /* As always, the first parameter (top) is in r0, and the second one (function)
       in r1. A stack begins at its upper end. */
    __asm__ volatile ("msr psp, r0\n\t"
                      "movs r0, #2\n\t"
                      "msr control, r0\n\t"     /* from here on, sp means PSP */
                      "isb\n\t"
                      "push {r4, lr}\n\t"
                      "blx r1\n\t"              /* call the function */
                      "pop {r4, lr}\n\t"
                      "movs r0, #0\n\t"
                      "msr control, r0\n\t"     /* back to the main stack */
                      "isb\n\t"
                      "bx lr");
    (void)top;                          /* only so that the compiler does not warn */
    (void)function;
}

int main(void)
{
    NVIC_ISER = 1u << 8;
    show_stack("main:      ");
    run_with(task_stack + WORDS, task);
    show_stack("main:      ");
    return 0;
}
