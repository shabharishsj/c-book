#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct timer {
    volatile uint32_t control;
    volatile uint32_t value;
    uint32_t reserved1[2];
    volatile uint32_t compare[4];
    uint32_t reserved2;
    volatile uint32_t flags;
};

int main(void)
{
    const uintptr_t timer2 = 0x40001000;

    printf("%X\n", (unsigned)offsetof(struct timer, compare));
    printf("%X\n", (unsigned)(timer2 + offsetof(struct timer, compare[2])));
    printf("%X\n", (unsigned)(timer2 + offsetof(struct timer, flags)));
    printf("%X\n", (unsigned)sizeof(struct timer));
    return 0;
}
