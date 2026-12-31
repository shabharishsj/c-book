#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct watchdog {
    volatile uint32_t load;
    const volatile uint32_t value;
    volatile uint32_t control;
    volatile uint32_t clear;
    uint32_t reserved[(0xC00 - 0x010) / 4];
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
