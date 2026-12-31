#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct watchdog {
    volatile uint32_t load;
    volatile uint32_t value;            /* TODO: only for reading */
    volatile uint32_t control;
    volatile uint32_t clear;
    /* TODO: a large gap */
    volatile uint32_t lock;
};

int main(void)
{
    printf("%s\n", offsetof(struct watchdog, clear) == 0x00C ? "clear ok" : "clear wrong");
    printf("%s\n", offsetof(struct watchdog, lock) == 0xC00 ? "lock ok" : "lock wrong");
    printf("%s\n", _Generic(&((struct watchdog *)0)->value,
                            const volatile uint32_t *: "value is only for reading",
                            default: "value can be written"));
    return 0;
}
