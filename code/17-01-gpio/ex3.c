#include <stdio.h>
#include "fake.h"
#include "reg.h"

enum { OUTPUT = 1, LAMP = 5 };

int main(void)
{
    uint32_t mode = 0;

    fake_reset();
    reg_write(&fake_clock, 1);
    reg_write(&fake_port.set, 1u << LAMP);
    mode = reg_read(&fake_port.mode) & ~(3u << (2 * LAMP));
    reg_write(&fake_port.mode, mode | (uint32_t)OUTPUT << (2 * LAMP));
    printf("%c\n", fake_level(LAMP));
    return 0;
}
