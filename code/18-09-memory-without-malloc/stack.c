#include "stack.h"

extern uint32_t bss_end;                        /* from the linker script */

enum { DISTANCE = 64 };                         /* do not paint ourselves */
static const uint32_t PAINT = 0xC5C5C5C5;

void stack_paint(void)
{
    uintptr_t here = (uintptr_t)__builtin_frame_address(0);

    for (volatile uint32_t *p = &bss_end; (uintptr_t)p < here - DISTANCE; p++) {
        *p = PAINT;
    }
}

uint32_t stack_never_used(void)
{
    uintptr_t here = (uintptr_t)__builtin_frame_address(0);
    const volatile uint32_t *p = &bss_end;

    while ((uintptr_t)p < here && *p == PAINT) {
        p++;
    }
    return (uint32_t)((uintptr_t)p - (uintptr_t)&bss_end);
}
