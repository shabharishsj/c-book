#include "say.h"

extern uint32_t bss_end;
extern uint32_t stack_top;

#define PATTERN 0xC5C5C5C5u

/* Paints from the end of the variables up to a little below ourselves. */
static void paint(void)
{
    /* where the stack is at the moment, minus some distance */
    uintptr_t limit = (uintptr_t)__builtin_frame_address(0) - 64;

    for (volatile uint32_t *p = &bss_end; (uintptr_t)p < limit; p++) {
        *p = PATTERN;
    }
}

/* The largest number of bytes that the stack has ever used. */
static uint32_t deepest(void)
{
    const uint32_t *p = &bss_end;

    while (p < &stack_top && *p == PATTERN) {
        p++;
    }
    return (uint32_t)((uintptr_t)&stack_top - (uintptr_t)p);
}

static uint32_t deep(uint32_t n)
{
    volatile uint32_t room[8];

    room[0] = n;
    return n == 0 ? 0 : deep(n - 1) + room[0];
}

int main(void)
{
    paint();
    say(deepest() < 200 ? "little stack so far\n" : "much stack\n");
    deep(20);
    say(deepest() > 800 ? "20 levels need more than 800 bytes\n" : "less than expected\n");
    return 0;
}
