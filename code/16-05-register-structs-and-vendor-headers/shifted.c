#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct panel {
    volatile uint32_t leds;             /* 0x00 */
    const volatile uint32_t buttons;    /* 0x08 in the manual! */
    volatile uint32_t clock_100hz;      /* 0x14 in the manual! */
};

int main(void)
{
    printf("buttons at 0x%02zX, clock at 0x%02zX\n",
           offsetof(struct panel, buttons), offsetof(struct panel, clock_100hz));
    return 0;
}
