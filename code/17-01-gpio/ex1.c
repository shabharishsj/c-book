#include <stdio.h>
#include "fake.h"
#include "gpio.h"
#include "reg.h"

int main(void)
{
    fake_reset();
    reg_write(&fake_clock, 1);
    gpio_output(&fake_port, 1, true);
    gpio_output(&fake_port, 4, false);
    gpio_input(&fake_port, 2, PULL_UP);
    printf("mode %08X\n", (unsigned)reg_read(&fake_port.mode));
    printf("pull %08X\n", (unsigned)reg_read(&fake_port.pull));
    printf("out  %08X\n", (unsigned)reg_read(&fake_port.out));
    printf("in   %08X\n", (unsigned)reg_read(&fake_port.in));
    return 0;
}
