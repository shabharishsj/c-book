#include <stdbool.h>
#include <stdio.h>
#include "port.h"

/* parity: PORT_PARITY_NONE, _EVEN or _ODD */
static bool port_settings(uint32_t *control, uint32_t clock, uint32_t speed, uint32_t parity)
{
    /* TODO */
    (void)control;
    (void)clock;
    (void)speed;
    (void)parity;
    return true;
}

static void test(uint32_t control, uint32_t clock, uint32_t speed, uint32_t parity)
{
    bool ok = port_settings(&control, clock, speed, parity);

    printf("%s 0x%08X\n", ok ? "ok    " : "refuse", (unsigned)control);
}

int main(void)
{
    test(0x00002000, 36000000, 115200, PORT_PARITY_NONE);
    test(0x0FFF2078, 36000000, 9600, PORT_PARITY_EVEN);
    test(0x00002000, 36000000, 1200, PORT_PARITY_NONE);
    test(0x00002000, 9600, 115200, PORT_PARITY_NONE);
    return 0;
}
